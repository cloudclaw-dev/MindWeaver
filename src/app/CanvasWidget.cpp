#include <QDir>
#include "CanvasWidget.h"

#include <QPainter>
#include <QScrollBar>
#include <QTransform>
#include <QJsonDocument>
#include <QFileDialog>
#include <QMenu>
#include <spdlog/spdlog.h>

// --- CanvasGraphicsView ---

void CanvasGraphicsView::canvasZoomIn()
{
    if (m_zoomLevel * ZOOM_FACTOR <= MAX_ZOOM) {
        m_zoomLevel *= ZOOM_FACTOR;
        scale(ZOOM_FACTOR, ZOOM_FACTOR);
    }
}

void CanvasGraphicsView::canvasZoomOut()
{
    if (m_zoomLevel / ZOOM_FACTOR >= MIN_ZOOM) {
        m_zoomLevel /= ZOOM_FACTOR;
        scale(1.0 / ZOOM_FACTOR, 1.0 / ZOOM_FACTOR);
    }
}

void CanvasGraphicsView::canvasFitToView()
{
    if (!scene())
        return;

    fitInView(scene()->itemsBoundingRect().adjusted(-50, -50, 50, 50),
              Qt::KeepAspectRatio);
    m_zoomLevel = transform().m11();
}

void CanvasGraphicsView::wheelEvent(QWheelEvent* event)
{
    if (event->modifiers() & Qt::ControlModifier) {
        if (event->angleDelta().y() > 0)
            canvasZoomIn();
        else
            canvasZoomOut();
        event->accept();
    } else {
        QGraphicsView::wheelEvent(event);
    }
}

void CanvasGraphicsView::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::MiddleButton ||
        (event->button() == Qt::LeftButton && event->modifiers().testFlag(Qt::ShiftModifier))) {
        m_isPanning = true;
        m_lastPanPoint = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }

    QGraphicsView::mousePressEvent(event);
}

void CanvasGraphicsView::mouseMoveEvent(QMouseEvent* event)
{
    if (m_isPanning) {
        QPoint delta = event->pos() - m_lastPanPoint;
        m_lastPanPoint = event->pos();
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
        event->accept();
        return;
    }

    QGraphicsView::mouseMoveEvent(event);
}

void CanvasGraphicsView::mouseReleaseEvent(QMouseEvent* event)
{
    if (m_isPanning) {
        m_isPanning = false;
        setCursor(Qt::ArrowCursor);
        event->accept();
        return;
    }

    QGraphicsView::mouseReleaseEvent(event);
}

// --- CanvasWidget ---

CanvasWidget::CanvasWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUI();

    // Auto-create a default empty model
    m_model = std::make_shared<DiagramModel>();
    connectModelSignals();
}

void CanvasWidget::setupUI()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Toggle button at top-right corner
    auto* buttonBar = new QHBoxLayout();
    buttonBar->setContentsMargins(4, 2, 4, 0);
    buttonBar->addStretch();

    m_toggleButton = new QPushButton("View JSON", this);
    m_toggleButton->setFixedSize(90, 26);
    m_toggleButton->setStyleSheet(
        "QPushButton {"
        "   background-color: #f0f0f5;"
        "   border: 1px solid #ccc;"
        "   border-radius: 4px;"
        "   font-size: 12px;"
        "   padding: 2px 8px;"
        "}"
        "QPushButton:hover {"
        "   background-color: #e0e0ea;"
        "}"
    );
    connect(m_toggleButton, &QPushButton::clicked,
            this, &CanvasWidget::onToggleView);
    buttonBar->addWidget(m_toggleButton);
    mainLayout->addLayout(buttonBar);

    // Stacked widget: page 0 = graphics view, page 1 = text editor
    m_stack = new QStackedWidget(this);

    // Graphics view page
    m_graphicsView = new CanvasGraphicsView(m_stack);
    m_stack->addWidget(m_graphicsView);

    // Text view page
    m_textEdit = new QTextEdit(m_stack);
    m_textEdit->setReadOnly(true);
    m_textEdit->setStyleSheet(
        "QTextEdit {"
        "   background-color: #1e1e2e;"
        "   color: #cdd6f4;"
        "   font-family: Consolas, 'Courier New', monospace;"
        "   font-size: 13px;"
        "   border: none;"
        "   padding: 8px;"
        "}"
    );
    m_stack->addWidget(m_textEdit);

    // PlantUML image page - use QGraphicsView for zoom/pan
    m_plantumlPage = new QWidget(m_stack);
    auto* pumlLayout = new QVBoxLayout(m_plantumlPage);
    pumlLayout->setContentsMargins(0, 0, 0, 0);

    m_plantumlStatusLabel = new QLabel("No diagram", m_plantumlPage);
    m_plantumlStatusLabel->setAlignment(Qt::AlignCenter);
    m_plantumlStatusLabel->setStyleSheet("color: #888; font-size: 14px;");
    pumlLayout->addWidget(m_plantumlStatusLabel);

    m_plantumlScene = new QGraphicsScene(this);
    m_plantumlView = new QGraphicsView(m_plantumlScene, m_plantumlPage);
    m_plantumlView->setRenderHint(QPainter::Antialiasing);
    m_plantumlView->setRenderHint(QPainter::SmoothPixmapTransform);
    m_plantumlView->setDragMode(QGraphicsView::ScrollHandDrag);
    m_plantumlView->setStyleSheet("background-color: white;");
    m_plantumlView->hide();
    m_plantumlView->installEventFilter(this);
    m_plantumlView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_plantumlView, &QGraphicsView::customContextMenuRequested,
            this, [this](const QPoint& pos) {
                if (m_plantumlPixmap.isNull()) return;
                QMenu menu;
                QAction* saveAct = menu.addAction("Save as Image...");
                if (menu.exec(m_plantumlView->mapToGlobal(pos)) == saveAct) {
                    onSavePlantUMLAsImage();
                }
            });
    pumlLayout->addWidget(m_plantumlView);

    m_stack->addWidget(m_plantumlPage);

    mainLayout->addWidget(m_stack, 1);

    // PlantUML renderer
    m_plantumlRenderer = new PlantUMLRenderer(this);
    connect(m_plantumlRenderer, &PlantUMLRenderer::renderingComplete,
            this, &CanvasWidget::onPlantUMLRendered);
    connect(m_plantumlRenderer, &PlantUMLRenderer::renderingFailed,
            this, &CanvasWidget::onPlantUMLFailed);

    setupScene();
}

void CanvasWidget::setupScene()
{
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(-5000, -5000, 10000, 10000);
    m_graphicsView->setScene(m_scene);

    m_graphicsView->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    m_graphicsView->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    m_graphicsView->setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    m_graphicsView->setResizeAnchor(QGraphicsView::AnchorUnderMouse);
    m_graphicsView->setDragMode(QGraphicsView::NoDrag);
    m_graphicsView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_graphicsView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_graphicsView->setBackgroundBrush(QBrush(QColor(250, 250, 252)));
}

void CanvasWidget::setModel(std::shared_ptr<DiagramModel> model)
{
    // Disconnect from old model
    if (m_model) {
        disconnect(m_model.get(), nullptr, this, nullptr);
    }

    m_model = model;
    connectModelSignals();
    rebuildAllItems();

    // Restore PlantUML if present
    if (!model->plantumlSource().isEmpty()) {
        m_plantumlText = model->plantumlSource();
        m_plantumlRenderer->renderToImage(m_plantumlText);
    }

    m_dirty = false;
    emit dirtyChanged(false);
}

void CanvasWidget::resetModel()
{
    if (m_model) {
        disconnect(m_model.get(), nullptr, this, nullptr);
    }

    m_model = std::make_shared<DiagramModel>();
    connectModelSignals();
    rebuildAllItems();
    m_dirty = false;
    emit dirtyChanged(false);
}

void CanvasWidget::setDirty(bool dirty)
{
    if (m_dirty == dirty)
        return;
    m_dirty = dirty;
    emit dirtyChanged(dirty);
}

void CanvasWidget::connectModelSignals()
{
    if (!m_model) return;

    connect(m_model.get(), &DiagramModel::nodeAdded,
            this, &CanvasWidget::onNodeAdded);
    connect(m_model.get(), &DiagramModel::nodeRemoved,
            this, &CanvasWidget::onNodeRemoved);
    connect(m_model.get(), &DiagramModel::nodeUpdated,
            this, &CanvasWidget::onNodeUpdated);
    connect(m_model.get(), &DiagramModel::edgeAdded,
            this, &CanvasWidget::onEdgeAdded);
    connect(m_model.get(), &DiagramModel::edgeRemoved,
            this, &CanvasWidget::onEdgeRemoved);

    // Mark dirty on any model content change
    connect(m_model.get(), &DiagramModel::nodeAdded,
            this, &CanvasWidget::onModelContentChanged);
    connect(m_model.get(), &DiagramModel::nodeRemoved,
            this, &CanvasWidget::onModelContentChanged);
    connect(m_model.get(), &DiagramModel::nodeUpdated,
            this, &CanvasWidget::onModelContentChanged);
    connect(m_model.get(), &DiagramModel::edgeAdded,
            this, &CanvasWidget::onModelContentChanged);
    connect(m_model.get(), &DiagramModel::edgeRemoved,
            this, &CanvasWidget::onModelContentChanged);
}

void CanvasWidget::onModelContentChanged()
{
    setDirty(true);
}

void CanvasWidget::rebuildAllItems()
{
    // Remove all existing items
    for (auto it = m_nodeItems.begin(); it != m_nodeItems.end(); ++it)
        m_scene->removeItem(it.value());
    for (auto it = m_edgeItems.begin(); it != m_edgeItems.end(); ++it)
        m_scene->removeItem(it.value());
    m_nodeItems.clear();
    m_edgeItems.clear();

    if (!m_model)
        return;

    // Rebuild nodes
    const auto& nodes = m_model->nodes();
    for (auto it = nodes.constBegin(); it != nodes.constEnd(); ++it) {
        auto* item = new NodeGraphicsItem(it.value());
        m_scene->addItem(item);
        m_nodeItems[it.key()] = item;
    }

    // Rebuild edges (must come after nodes so they can find source/target)
    const auto& edges = m_model->edges();
    for (auto it = edges.constBegin(); it != edges.constEnd(); ++it) {
        auto edge = it.value();
        auto* sourceItem = m_nodeItems.value(edge->sourceId());
        auto* targetItem = m_nodeItems.value(edge->targetId());
        auto* item = new EdgeGraphicsItem(edge, sourceItem, targetItem);
        m_scene->addItem(item);
        m_edgeItems[it.key()] = item;
    }

    // Refresh text view if in text mode
    if (m_viewMode == ViewMode::Text)
        refreshTextContent();
}

void CanvasWidget::onNodeAdded(const QString& nodeId)
{
    if (m_nodeItems.contains(nodeId))
        return;

    auto node = m_model->getNode(nodeId);
    if (!node)
        return;

    auto* item = new NodeGraphicsItem(node);
    m_scene->addItem(item);
    m_nodeItems[nodeId] = item;

    if (m_viewMode == ViewMode::Text)
        refreshTextContent();
}

void CanvasWidget::onNodeRemoved(const QString& nodeId)
{
    auto it = m_nodeItems.find(nodeId);
    if (it != m_nodeItems.end()) {
        m_scene->removeItem(it.value());
        delete it.value();
        m_nodeItems.erase(it);
    }

    if (m_viewMode == ViewMode::Text)
        refreshTextContent();
}

void CanvasWidget::onNodeUpdated(const QString& nodeId)
{
    auto it = m_nodeItems.find(nodeId);
    if (it != m_nodeItems.end()) {
        it.value()->updateFromData();
        it.value()->update();
    }

    // Update connected edges
    for (auto eit = m_edgeItems.begin(); eit != m_edgeItems.end(); ++eit) {
        eit.value()->updatePath();
        eit.value()->update();
    }

    if (m_viewMode == ViewMode::Text)
        refreshTextContent();
}

void CanvasWidget::onEdgeAdded(const QString& edgeId)
{
    if (m_edgeItems.contains(edgeId))
        return;

    auto edge = m_model->getEdge(edgeId);
    if (!edge)
        return;

    auto* sourceItem = m_nodeItems.value(edge->sourceId());
    auto* targetItem = m_nodeItems.value(edge->targetId());
    auto* item = new EdgeGraphicsItem(edge, sourceItem, targetItem);
    m_scene->addItem(item);
    m_edgeItems[edgeId] = item;

    if (m_viewMode == ViewMode::Text)
        refreshTextContent();
}

void CanvasWidget::onEdgeRemoved(const QString& edgeId)
{
    auto it = m_edgeItems.find(edgeId);
    if (it != m_edgeItems.end()) {
        m_scene->removeItem(it.value());
        delete it.value();
        m_edgeItems.erase(it);
    }

    if (m_viewMode == ViewMode::Text)
        refreshTextContent();
}

void CanvasWidget::onToggleView()
{
    // Cycle: PlantUML -> Text -> PlantUML
    if (m_viewMode == ViewMode::PlantUML) {
        setViewMode(ViewMode::Text);
    } else {
        setViewMode(ViewMode::PlantUML);
    }
}

void CanvasWidget::setViewMode(ViewMode mode)
{
    m_viewMode = mode;

    if (mode == ViewMode::Text) {
        refreshTextContent();
        m_stack->setCurrentIndex(1);
        m_toggleButton->setText("View PlantUML");
    } else if (mode == ViewMode::PlantUML) {
        m_stack->setCurrentIndex(2);
        m_toggleButton->setText("View JSON");
        if (m_plantumlText.isEmpty() && !m_plantumlPixmapItem) {
            m_plantumlStatusLabel->setText("No PlantUML diagram available");
            m_plantumlStatusLabel->show();
            m_plantumlView->hide();
        }
    } else {
        m_stack->setCurrentIndex(0);
        m_toggleButton->setText("View PlantUML");
    }
}

void CanvasWidget::refreshTextContent()
{
    if (!m_model)
        return;

    // Build JSON without plantumlSource (shown separately below)
    QJsonObject obj = m_model->toJson();
    QString pumlSource = obj.take("plantumlSource").toString();
    QJsonDocument doc(obj);
    QString jsonStr = QString::fromUtf8(doc.toJson(QJsonDocument::Indented));

    if (!pumlSource.isEmpty()) {
        jsonStr += "\n\n── PlantUML Source ──\n\n" + pumlSource;
    }

    m_textEdit->setPlainText(jsonStr);
}

void CanvasWidget::zoomIn()
{
    if (m_viewMode == ViewMode::PlantUML && m_plantumlView->isVisible()) {
        m_pumlZoom *= 1.15;
        m_pumlZoom = qBound(0.1, m_pumlZoom, 20.0);
        m_plantumlView->resetTransform();
        m_plantumlView->scale(m_pumlZoom, m_pumlZoom);
    } else {
        m_graphicsView->canvasZoomIn();
    }
}

void CanvasWidget::zoomOut()
{
    if (m_viewMode == ViewMode::PlantUML && m_plantumlView->isVisible()) {
        m_pumlZoom /= 1.15;
        m_pumlZoom = qBound(0.1, m_pumlZoom, 20.0);
        m_plantumlView->resetTransform();
        m_plantumlView->scale(m_pumlZoom, m_pumlZoom);
    } else {
        m_graphicsView->canvasZoomOut();
    }
}

void CanvasWidget::fitToView()
{
    if (m_viewMode == ViewMode::PlantUML && m_plantumlView->isVisible()) {
        m_plantumlView->fitInView(m_plantumlScene->itemsBoundingRect(), Qt::KeepAspectRatio);
        m_pumlZoom = m_plantumlView->transform().m11();
    } else {
        m_graphicsView->canvasFitToView();
    }
}

// --- PlantUML rendering ---

bool CanvasWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_plantumlView && event->type() == QEvent::Wheel) {
        auto* wheelEvent = static_cast<QWheelEvent*>(event);
        double factor = (wheelEvent->angleDelta().y() > 0) ? 1.15 : 1.0 / 1.15;
        m_pumlZoom *= factor;
        m_pumlZoom = qBound(0.1, m_pumlZoom, 20.0);
        m_plantumlView->resetTransform();
        m_plantumlView->scale(m_pumlZoom, m_pumlZoom);
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void CanvasWidget::setPlantUMLText(const QString& text)
{
    m_plantumlText = text;

    // Store in model
    if (m_model) {
        m_model->setPlantumlSource(text);
    }

    // Show rendering status
    m_plantumlStatusLabel->setText("Rendering PlantUML...");
    m_plantumlStatusLabel->show();
    m_plantumlView->hide();

    // Switch to PlantUML view
    setViewMode(ViewMode::PlantUML);

    // Start async rendering
    m_plantumlRenderer->renderToImage(text);
}

void CanvasWidget::setPlantUMLImage(const QImage& image)
{
    if (image.isNull()) {
        setPlantUMLError("Received empty image from PlantUML");
        return;
    }

    QPixmap pixmap = QPixmap::fromImage(image);
    m_plantumlPixmap = pixmap;

    spdlog::info("PlantUML image: {}x{} pixels", pixmap.width(), pixmap.height());

    m_plantumlScene->clear();
    m_plantumlPixmapItem = m_plantumlScene->addPixmap(pixmap);
    m_plantumlScene->setSceneRect(pixmap.rect());

    // Auto-fit view
    m_pumlZoom = 1.0;
    m_plantumlView->resetTransform();

    QSize viewSize = m_plantumlView->viewport()->size();
    if (viewSize.width() > 20 && viewSize.height() > 20) {
        double scaleX = (viewSize.width() - 20) / (double)pixmap.width();
        double scaleY = (viewSize.height() - 20) / (double)pixmap.height();
        double fitScale = qMin(scaleX, scaleY);
        if (fitScale > 4.0) fitScale = 4.0;
        m_pumlZoom = fitScale;
        m_plantumlView->scale(fitScale, fitScale);
    }

    m_plantumlView->show();
    m_plantumlStatusLabel->hide();

    if (m_stack->currentIndex() != 2) {
        m_stack->setCurrentIndex(2);
    }
    m_plantumlView->viewport()->update();
    m_plantumlView->update();

    setDirty(true);
}

void CanvasWidget::setPlantUMLError(const QString& error)
{
    m_plantumlStatusLabel->setText(QString("Rendering failed: %1").arg(error));
    m_plantumlStatusLabel->setStyleSheet("color: #c00; font-size: 13px;");
    m_plantumlStatusLabel->show();
    m_plantumlView->hide();
}

void CanvasWidget::onPlantUMLRendered(const QImage& image)
{
    spdlog::info("onPlantUMLRendered: image {}x{}", image.width(), image.height());
    setPlantUMLImage(image);
    spdlog::info("PlantUML image displayed on canvas");
}

void CanvasWidget::onPlantUMLFailed(const QString& error)
{
    setPlantUMLError(error);
    spdlog::error("PlantUML rendering failed on canvas: {}", error.toStdString());
}

void CanvasWidget::onSavePlantUMLAsImage()
{
    if (m_plantumlPixmap.isNull()) return;

    QString filePath = QFileDialog::getSaveFileName(
        this, "Save Diagram as Image", QString(),
        "PNG Files (*.png);;JPEG Files (*.jpg);;All Files (*)");
    if (filePath.isEmpty()) return;

    if (m_plantumlPixmap.save(filePath)) {
        spdlog::info("PlantUML image saved to: {}", filePath.toStdString());
    } else {
        spdlog::error("Failed to save PlantUML image to: {}", filePath.toStdString());
    }
}
