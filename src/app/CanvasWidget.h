#pragma once

#include <QWidget>
#include <QImage>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QWheelEvent>
#include <QStackedWidget>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>

#include <QVBoxLayout>
#include <memory>

#include "model/DiagramModel.h"
#include "renderer/NodeGraphicsItem.h"
#include "renderer/EdgeGraphicsItem.h"
#include "renderer/PlantUMLRenderer.h"

// Custom QGraphicsView that handles zoom/pan internally
class CanvasGraphicsView : public QGraphicsView {
    Q_OBJECT

public:
    explicit CanvasGraphicsView(QWidget* parent = nullptr)
        : QGraphicsView(parent) {}

    void canvasZoomIn();
    void canvasZoomOut();
    void canvasFitToView();

protected:
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    bool m_isPanning = false;
    QPoint m_lastPanPoint;
    double m_zoomLevel = 1.0;

    static constexpr double MIN_ZOOM = 0.1;
    static constexpr double MAX_ZOOM = 10.0;
    static constexpr double ZOOM_FACTOR = 1.15;
};

class CanvasWidget : public QWidget {
    Q_OBJECT

public:
    explicit CanvasWidget(QWidget* parent = nullptr);
    ~CanvasWidget() override = default;

    void setModel(std::shared_ptr<DiagramModel> model);
    std::shared_ptr<DiagramModel> model() const { return m_model; }

    // Reset to a fresh empty model (for New on current tab)
    void resetModel();

    // Dirty tracking
    bool isDirty() const { return m_dirty; }
    void setDirty(bool dirty);

    void zoomIn();
    void zoomOut();
    void fitToView();

    enum class ViewMode { Graphics, Text, PlantUML };
    void setViewMode(ViewMode mode);
    ViewMode viewMode() const { return m_viewMode; }

    // PlantUML rendering
    void setPlantUMLText(const QString& text);
    void setPlantUMLImage(const QImage& image);
    void setPlantUMLError(const QString& error);
    QString plantUMLText() const { return m_plantumlText; }

signals:
    void nodeSelected(const QString& nodeId);
    void selectionCleared();
    void dirtyChanged(bool dirty);

private slots:
    void onNodeAdded(const QString& nodeId);
    void onNodeRemoved(const QString& nodeId);
    void onNodeUpdated(const QString& nodeId);
    void onEdgeAdded(const QString& edgeId);
    void onEdgeRemoved(const QString& edgeId);
    void onToggleView();
    void onModelContentChanged();
    void onPlantUMLRendered(const QImage& image);
    void onPlantUMLFailed(const QString& error);
    void onSavePlantUMLAsImage();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void setupUI();
    void setupScene();
    void rebuildAllItems();
    void drawBackgroundGrid();
    void refreshTextContent();
    void connectModelSignals();

    // UI components
    QStackedWidget* m_stack = nullptr;
    CanvasGraphicsView* m_graphicsView = nullptr;
    QTextEdit* m_textEdit = nullptr;
    QPushButton* m_toggleButton = nullptr;
    QGraphicsView* m_plantumlView = nullptr;
    QGraphicsScene* m_plantumlScene = nullptr;
    QWidget* m_plantumlPage = nullptr;
    QLabel* m_plantumlStatusLabel = nullptr;

    // PlantUML
    PlantUMLRenderer* m_plantumlRenderer = nullptr;
    QString m_plantumlText;
    QGraphicsPixmapItem* m_plantumlPixmapItem = nullptr;
    QPixmap m_plantumlPixmap;
    double m_pumlZoom = 1.0;

    QGraphicsScene* m_scene = nullptr;
    std::shared_ptr<DiagramModel> m_model;

    QHash<QString, NodeGraphicsItem*> m_nodeItems;
    QHash<QString, EdgeGraphicsItem*> m_edgeItems;

    ViewMode m_viewMode = ViewMode::Graphics;
    bool m_dirty = false;
};
