#include "MainWindow.h"

#include <QFileDialog>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QInputDialog>
#include <QJsonDocument>
#include <QCloseEvent>
#include <QFileInfo>
#include <QIcon>
#include <QPixmap>

#include <spdlog/spdlog.h>

#include "ai/PromptBuilder.h"
#include "ai/ResponseParser.h"
#include "ai/IntentClassifier.h"
#include "ai/AISettingsWidget.h"

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("MindWeaver");
    setWindowIcon(QIcon(":/icon.png"));
    resize(1400, 900);
    setupMenuBar();
    setupToolBar();
    setupCentralWidget();
    setupStatusBar();
    connectSignals();

    // Load AI config
    AIConfigManager::instance().load();

    // Initialize AI client
    m_aiClient = new AIClient(this);
    m_aiClient->setConfig(AIConfigManager::instance().config());

    connect(m_aiClient, &AIClient::chunkReceived,
            this, &MainWindow::onAIChunkReceived);
    connect(m_aiClient, &AIClient::completed,
            this, &MainWindow::onAICompleted);
    connect(m_aiClient, &AIClient::errorOccurred,
            this, &MainWindow::onAIError);

    // Try to restore previous session; if none, create initial canvas
    restoreSession();
    if (m_tabWidget->count() == 0) {
        m_untitledCounter++;
        addNewCanvas(QString("Untitled-%1").arg(m_untitledCounter));
    }
}

MainWindow::~MainWindow()
{
    saveCurrentSession();
    qDeleteAll(m_tabStates);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    saveCurrentSession();
    event->accept();
}

void MainWindow::setupMenuBar()
{
    // File menu
    QMenu* fileMenu = menuBar()->addMenu("&File");

    QAction* newAction = fileMenu->addAction("&New");
    newAction->setShortcut(QKeySequence::New);
    connect(newAction, &QAction::triggered, this, &MainWindow::onNewFile);

    QAction* openAction = fileMenu->addAction("&Open...");
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::onOpenFile);

    fileMenu->addSeparator();

    QAction* saveAction = fileMenu->addAction("&Save");
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &MainWindow::onSaveFile);

    QAction* saveAsAction = fileMenu->addAction("Save &As...");
    saveAsAction->setShortcut(QKeySequence::SaveAs);
    connect(saveAsAction, &QAction::triggered, this, &MainWindow::onSaveFileAs);

    fileMenu->addSeparator();

    QAction* exitAction = fileMenu->addAction("E&xit");
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QMainWindow::close);

    // View menu
    QMenu* viewMenu = menuBar()->addMenu("&View");

    QAction* zoomInAction = viewMenu->addAction("Zoom &In");
    zoomInAction->setShortcut(QKeySequence::ZoomIn);
    connect(zoomInAction, &QAction::triggered, this, [this]() {
        if (auto* canvas = currentCanvas())
            canvas->zoomIn();
    });

    QAction* zoomOutAction = viewMenu->addAction("Zoom &Out");
    zoomOutAction->setShortcut(QKeySequence::ZoomOut);
    connect(zoomOutAction, &QAction::triggered, this, [this]() {
        if (auto* canvas = currentCanvas())
            canvas->zoomOut();
    });

    QAction* fitAction = viewMenu->addAction("&Fit to View");
    fitAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_0));
    connect(fitAction, &QAction::triggered, this, [this]() {
        if (auto* canvas = currentCanvas())
            canvas->fitToView();
    });

    // AI menu
    QMenu* aiMenu = menuBar()->addMenu("&AI");

    QAction* aiSettingsAction = aiMenu->addAction("AI &Settings...");
    aiSettingsAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Comma));
    connect(aiSettingsAction, &QAction::triggered, this, &MainWindow::onAISettings);

    // Help menu
    QMenu* helpMenu = menuBar()->addMenu("&Help");
    QAction* aboutAction = helpMenu->addAction("&About MindWeaver");
    connect(aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
}

void MainWindow::setupToolBar()
{
    QToolBar* toolbar = addToolBar("Main");
    toolbar->setMovable(false);

    QAction* newAction = toolbar->addAction("New");
    connect(newAction, &QAction::triggered, this, &MainWindow::onNewFile);

    QAction* openAction = toolbar->addAction("Open");
    connect(openAction, &QAction::triggered, this, &MainWindow::onOpenFile);

    QAction* saveAction = toolbar->addAction("Save");
    connect(saveAction, &QAction::triggered, this, &MainWindow::onSaveFile);

    toolbar->addSeparator();

    QAction* zoomInAction = toolbar->addAction("Zoom In");
    connect(zoomInAction, &QAction::triggered, this, [this]() {
        if (auto* canvas = currentCanvas())
            canvas->zoomIn();
    });

    QAction* zoomOutAction = toolbar->addAction("Zoom Out");
    connect(zoomOutAction, &QAction::triggered, this, [this]() {
        if (auto* canvas = currentCanvas())
            canvas->zoomOut();
    });

    QAction* fitAction = toolbar->addAction("Fit");
    connect(fitAction, &QAction::triggered, this, [this]() {
        if (auto* canvas = currentCanvas())
            canvas->fitToView();
    });

    toolbar->addSeparator();

    QAction* aiSettingsAction = toolbar->addAction("AI Settings");
    connect(aiSettingsAction, &QAction::triggered, this, &MainWindow::onAISettings);
}

void MainWindow::setupCentralWidget()
{
    auto* centralWidget = new QWidget(this);
    auto* outerLayout = new QVBoxLayout(centralWidget);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);

    // Horizontal splitter: canvas area (left) | chat panel (right)
    auto* splitter = new QSplitter(Qt::Horizontal, this);

    // --- Left side: tab widget (canvas) ---
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setTabsClosable(true);
    m_tabWidget->setMovable(true);
    splitter->addWidget(m_tabWidget);

    // --- Right side: chat panel ---
    auto* chatPanel = new QWidget(this);
    auto* chatLayout = new QVBoxLayout(chatPanel);
    chatLayout->setContentsMargins(0, 0, 0, 0);
    chatLayout->setSpacing(0);

    auto* chatTitle = new QLabel("Chat History", chatPanel);
    chatTitle->setAlignment(Qt::AlignCenter);
    chatTitle->setStyleSheet(
        "QLabel {"
        "   background-color: #f0f0f5;"
        "   padding: 6px;"
        "   font-weight: bold;"
        "   font-size: 13px;"
        "   border-bottom: 1px solid #ddd;"
        "}"
    );
    chatLayout->addWidget(chatTitle);

    m_chatHistory = new ChatHistory(chatPanel);
    chatLayout->addWidget(m_chatHistory, 1);

    m_inputBar = new InputBar(chatPanel);
    chatLayout->addWidget(m_inputBar);

    chatPanel->setMinimumWidth(280);
    splitter->addWidget(chatPanel);

    // Set initial sizes: canvas 70%, chat 30%
    splitter->setStretchFactor(0, 7);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes({700, 300});

    outerLayout->addWidget(splitter, 1);

    setCentralWidget(centralWidget);
}

void MainWindow::setupStatusBar()
{
    m_statusLabel = new QLabel("Ready", this);
    statusBar()->addWidget(m_statusLabel, 1);
}

void MainWindow::connectSignals()
{
    connect(m_inputBar, &InputBar::inputSubmitted,
            this, &MainWindow::onInputSubmitted);

    connect(m_tabWidget, &QTabWidget::currentChanged,
            this, &MainWindow::onTabChanged);

    connect(m_tabWidget, &QTabWidget::tabCloseRequested,
            this, &MainWindow::onTabCloseRequested);
}

void MainWindow::addNewCanvas(const QString& name)
{
    auto* canvas = new CanvasWidget(this);
    auto* state = new TabState();
    state->name = name;
    state->dirty = false;

    int index = m_tabWidget->addTab(canvas, name);
    m_tabStates.insert(index, state);
    m_tabWidget->setCurrentIndex(index);

    // Connect dirtyChanged signal from CanvasWidget for dirty tracking
    connect(canvas, &CanvasWidget::dirtyChanged,
            this, &MainWindow::onCanvasDirtyChanged);

    updateTabTitle(index);
}

CanvasWidget* MainWindow::currentCanvas() const
{
    return qobject_cast<CanvasWidget*>(m_tabWidget->currentWidget());
}

TabState* MainWindow::currentTabState()
{
    return tabStateAt(m_tabWidget->currentIndex());
}

TabState* MainWindow::tabStateAt(int index)
{
    if (index < 0 || index >= m_tabStates.size())
        return nullptr;
    return m_tabStates[index];
}

// --- Dirty tracking (Bug 2) ---

void MainWindow::markDirty(int index)
{
    auto* state = tabStateAt(index);
    if (state && !state->dirty) {
        state->dirty = true;
        updateTabTitle(index);
    }
}

void MainWindow::markClean(int index)
{
    auto* state = tabStateAt(index);
    if (state && state->dirty) {
        state->dirty = false;
        // Sync back to canvas widget
        auto* canvas = qobject_cast<CanvasWidget*>(m_tabWidget->widget(index));
        if (canvas)
            canvas->setDirty(false);
        updateTabTitle(index);
    }
}

void MainWindow::updateTabTitle(int index)
{
    auto* state = tabStateAt(index);
    if (!state)
        return;

    QString title = state->dirty ? (QString("*") + state->name) : state->name;
    if (index >= 0 && index < m_tabWidget->count())
        m_tabWidget->setTabText(index, title);

    // Set tooltip with diagram type info
    QString tooltip = state->name;
    if (state->diagramTypeLocked) {
        tooltip += QString("\nDiagram type: %1")
            .arg(DiagramModel::diagramTypeToString(state->lockedDiagramType));
    } else {
        tooltip += "\nDiagram type: not set";
    }
    if (index >= 0 && index < m_tabWidget->count())
        m_tabWidget->setTabToolTip(index, tooltip);
}

void MainWindow::onCanvasDirtyChanged(bool dirty)
{
    // Find which canvas sent this signal
    auto* canvas = qobject_cast<CanvasWidget*>(sender());
    if (!canvas) return;

    for (int i = 0; i < m_tabWidget->count(); ++i) {
        if (m_tabWidget->widget(i) == canvas) {
            auto* state = tabStateAt(i);
            if (state) {
                state->dirty = dirty;
                updateTabTitle(i);
            }
            return;
        }
    }
}

// --- Bug 1: New File creates a NEW tab (keeps all existing tabs open) ---

void MainWindow::onNewFile()
{
    // Save current tab's chat history before switching
    auto* oldState = currentTabState();
    if (oldState && m_chatHistory) {
        oldState->conversationHistory = m_chatHistory->toJsonArray();
    }

    m_untitledCounter++;
    QString name = QString("Untitled-%1").arg(m_untitledCounter);
    addNewCanvas(name);
    // New tabs start with an empty chat
    m_chatHistory->clearHistory();
    m_statusLabel->setText("New tab created");
    spdlog::info("New tab created: {}", name.toUtf8().toStdString());
}

void MainWindow::onOpenFile()
{
    QString filePath = QFileDialog::getOpenFileName(
        this, "Open MindWeaver Project", QString(),
        "MindWeaver Files (*.mw);;All Files (*)");

    if (filePath.isEmpty())
        return;

    auto result = m_fileManager.loadProject(filePath);
    if (!result.success) {
        QMessageBox::critical(this, "Error",
            QString("Failed to open file:\n%1").arg(result.error));
        spdlog::error("Failed to open file: {}", result.error.toUtf8().toStdString());
        return;
    }

    // Open each canvas from the project as new tabs
    int canvasIndex = 0;
    for (auto& [canvasId, model] : result.data.canvases) {
        canvasIndex++;
        auto* canvas = new CanvasWidget(this);
        QString tabName = model->canvasName().isEmpty()
            ? QFileInfo(filePath).fileName()
            : model->canvasName();
        int index = m_tabWidget->addTab(canvas, tabName);

        auto* state = new TabState();
        state->name = tabName;
        state->filePath = filePath;
        state->dirty = false;

        // Set diagram type lock if model has nodes or a non-generic type
        if (model->nodeCount() > 0 || model->diagramType() != DiagramModel::DiagramType::Generic) {
            state->diagramTypeLocked = true;
            state->lockedDiagramType = model->diagramType();
        }

        m_tabStates.insert(index, state);
        canvas->setModel(model);

        // Connect dirtyChanged signal for dirty tracking
        connect(canvas, &CanvasWidget::dirtyChanged,
                this, &MainWindow::onCanvasDirtyChanged);

        updateTabTitle(index);
    }

    if (m_tabWidget->count() > 0) {
        m_tabWidget->setCurrentIndex(m_tabWidget->count() - 1);
    }

    m_statusLabel->setText(QString("Opened: %1").arg(filePath));
    spdlog::info("Opened project: {}", filePath.toUtf8().toStdString());
}

void MainWindow::onSaveFile()
{
    auto* state = currentTabState();
    if (!state)
        return;

    if (state->filePath.isEmpty()) {
        onSaveFileAs();
        return;
    }

    saveToFile(state->filePath);
}

void MainWindow::onSaveFileAs()
{
    QString filePath = QFileDialog::getSaveFileName(
        this, "Save MindWeaver Project", QString(),
        "MindWeaver Files (*.mw);;All Files (*)");

    if (filePath.isEmpty())
        return;

    if (!filePath.endsWith(".mw"))
        filePath += ".mw";

    saveToFile(filePath);
}

void MainWindow::saveToFile(const QString& filePath)
{
    int idx = m_tabWidget->currentIndex();
    auto* canvas = currentCanvas();
    auto* state = currentTabState();
    if (!canvas || !state)
        return;

    FileManager::ProjectData project;
    project.name = state->name;

    // Save the current tab's canvas
    if (canvas->model()) {
        project.canvases.emplace_back(
            QString("canvas-1"),
            canvas->model());
    }

    auto error = m_fileManager.saveProject(filePath, project);
    if (error.has_value()) {
        QMessageBox::critical(this, "Error",
            QString("Failed to save file:\n%1").arg(error.value()));
        spdlog::error("Failed to save file: {}", error.value().toUtf8().toStdString());
        return;
    }

    // Bug 2: Remove star on save
    QFileInfo fi(filePath);
    state->filePath = filePath;
    state->name = fi.completeBaseName();
    markClean(idx);

    setWindowTitle(QString("MindWeaver - %1").arg(filePath));
    m_statusLabel->setText(QString("Saved: %1").arg(filePath));
    spdlog::info("Saved project: {}", filePath.toUtf8().toStdString());
}

// --- AI interaction ---

void MainWindow::onInputSubmitted(const QString& text)
{
    if (text.trimmed().isEmpty())
        return;

    auto* canvas = currentCanvas();
    auto* state = currentTabState();
    if (!canvas || !canvas->model() || !state) {
        m_statusLabel->setText("No active canvas");
        return;
    }

    spdlog::info("User input: {}", text.toUtf8().toStdString());
    m_statusLabel->setText("AI: Thinking...");
    m_streamingContent.clear();

    // Show user message in chat history
    m_chatHistory->addUserMessage(text);
    // Add placeholder for AI streaming response
    m_chatHistory->addAssistantMessage("");

    // Classify intent locally
    auto intent = IntentClassifier::classify(text);
    spdlog::info("Intent: {}", IntentClassifier::intentToString(intent).toUtf8().toStdString());

    auto model = canvas->model();

    // Detect requested diagram type from user input
    QString lowerText = text.toLower();
    DiagramModel::DiagramType requestedType = DiagramModel::DiagramType::Generic;
    if (lowerText.contains("class diagram") || lowerText.contains("uml class"))
        requestedType = DiagramModel::DiagramType::ClassDiagram;
    else if (lowerText.contains("sequence diagram") || lowerText.contains("interaction diagram"))
        requestedType = DiagramModel::DiagramType::SequenceDiagram;
    else if (lowerText.contains("mind map") || lowerText.contains("mindmap"))
        requestedType = DiagramModel::DiagramType::MindMap;
    else if (lowerText.contains("flow chart") || lowerText.contains("flowchart") || lowerText.contains("flow diagram"))
        requestedType = DiagramModel::DiagramType::FlowChart;
    else if (lowerText.contains("activity diagram"))
        requestedType = DiagramModel::DiagramType::ActivityDiagram;
    else if (lowerText.contains("er diagram") || lowerText.contains("entity relationship"))
        requestedType = DiagramModel::DiagramType::ERDiagram;
    else if (lowerText.contains("architecture diagram") || lowerText.contains("system diagram"))
        requestedType = DiagramModel::DiagramType::ArchitectureDiagram;

    // Bug 4: Check diagram type lock - reject mismatched types
    if (state->diagramTypeLocked && requestedType != DiagramModel::DiagramType::Generic
        && requestedType != state->lockedDiagramType) {
        QString currentTypeName = DiagramModel::diagramTypeToString(state->lockedDiagramType);
        QString requestedTypeName = DiagramModel::diagramTypeToString(requestedType);
        QString errMsg = QString(
            "This tab is locked to '%1'. Cannot create '%2' elements here. "
            "Please use File > New to create a new tab for a different diagram type.")
            .arg(currentTypeName, requestedTypeName);
        m_chatHistory->updateLastAssistantMessage(errMsg);
        m_statusLabel->setText("Diagram type mismatch");
        spdlog::warn("Diagram type mismatch: locked={}, requested={}",
                     currentTypeName.toStdString(), requestedTypeName.toStdString());
        return;
    }

    // Lock diagram type on first create action if not already locked
    if (!state->diagramTypeLocked && intent == IntentClassifier::Intent::Create
        && requestedType != DiagramModel::DiagramType::Generic) {
        state->diagramTypeLocked = true;
        state->lockedDiagramType = requestedType;
        model->setDiagramType(requestedType);
        updateTabTitle(m_tabWidget->currentIndex());
    }

    // Build messages via PromptBuilder
    QJsonObject canvasState = PromptBuilder::canvasContext(*model);
    QJsonArray messages = PromptBuilder::buildMessages(
        text, model->diagramType(), canvasState, state->conversationHistory);

    // Store user message in per-tab conversation history
    {
        QJsonObject userMsg;
        userMsg["role"] = "user";
        userMsg["content"] = text;
        state->conversationHistory.append(userMsg);
    }

    // Send to AI
    m_inputBar->setEnabled(false);
    m_aiClient->setConfig(AIConfigManager::instance().config());
    m_aiClient->chatAsync(messages);
}

void MainWindow::onTabChanged(int index)
{
    // Save chat history of all tabs (simple approach)
    for (int i = 0; i < m_tabStates.size() && i < m_tabWidget->count(); ++i) {
        auto* s = m_tabStates[i];
        if (s && m_chatHistory && i != index) {
            s->conversationHistory = m_chatHistory->toJsonArray();
        }
    }

    // Restore chat history for the newly selected tab
    auto* state = tabStateAt(index);
    if (state) {
        m_chatHistory->loadFromJsonArray(state->conversationHistory);
    } else {
        m_chatHistory->clearHistory();
    }

    auto* canvas = currentCanvas();
    if (canvas) {
        QString extra;
        if (state && state->diagramTypeLocked) {
            extra = QString(" | Type: %1")
                .arg(DiagramModel::diagramTypeToString(state->lockedDiagramType));
        }
        m_statusLabel->setText(
            QString("Canvas: %1 | Nodes: %2%3")
                .arg(state ? state->name : QString("Untitled"))
                .arg(canvas->model() ? canvas->model()->nodeCount() : 0)
                .arg(extra));
    }
}

void MainWindow::onTabCloseRequested(int index)
{
    if (m_tabWidget->count() <= 1) {
        QMessageBox::information(this, "Info",
            "Cannot close the last canvas tab.");
        return;
    }

    // Remove tab state
    auto* state = m_tabStates.takeAt(index);
    delete state;

    m_tabWidget->removeTab(index);
}

void MainWindow::onAISettings()
{
    AISettingsWidget dialog(this);
    connect(&dialog, &AISettingsWidget::configChanged, this, [this](const AIConfig& config) {
        m_aiClient->setConfig(config);
    });

    if (dialog.exec() == QDialog::Accepted) {
        m_aiClient->setConfig(AIConfigManager::instance().config());
    }
}

void MainWindow::onAIChunkReceived(const QString& partial)
{
    m_streamingContent += partial;

    // Update chat history with streaming content
    m_chatHistory->updateLastAssistantMessage(m_streamingContent);

    m_statusLabel->setText("AI: Thinking...");
}

void MainWindow::onAICompleted(const QString& fullContent)
{
    m_inputBar->setEnabled(true);

    auto* canvas = currentCanvas();
    auto* state = currentTabState();
    if (!canvas || !canvas->model()) {
        m_statusLabel->setText("No active canvas");
        return;
    }

    // Parse the response
    auto parsed = ResponseParser::parse(fullContent);

    // Update the chat bubble with a clean display
    if (parsed.valid && !parsed.explanation.isEmpty()) {
        m_chatHistory->updateLastAssistantMessage(parsed.explanation);
    } else {
        m_chatHistory->updateLastAssistantMessage(fullContent);
    }

    if (!parsed.valid) {
        m_statusLabel->setText(QString("Parse error: %1").arg(parsed.error));
        spdlog::warn("Failed to parse AI response: {}", parsed.error.toUtf8().toStdString());
        return;
    }

    // Store assistant response in per-tab conversation history
    if (state) {
        QJsonObject assistantMsg;
        assistantMsg["role"] = "assistant";
        assistantMsg["content"] = fullContent;
        state->conversationHistory.append(assistantMsg);
    }

    // Apply changes to the model
    ResponseParser::applyToModel(parsed, *canvas->model());

    // If PlantUML text was extracted, render it on the canvas
    if (!parsed.plantumlText.isEmpty()) {
        canvas->setPlantUMLText(parsed.plantumlText);
        spdlog::info("PlantUML text extracted, triggering render");
    }

    // Bug 4: Lock diagram type after first create if not yet locked
    if (state && !state->diagramTypeLocked && parsed.action == "create") {
        auto modelDt = canvas->model()->diagramType();
        if (modelDt != DiagramModel::DiagramType::Generic) {
            state->diagramTypeLocked = true;
            state->lockedDiagramType = modelDt;
            updateTabTitle(m_tabWidget->currentIndex());
        } else if (!parsed.nodes.isEmpty()) {
            // If still generic but nodes were created, lock as generic
            state->diagramTypeLocked = true;
            state->lockedDiagramType = DiagramModel::DiagramType::Generic;
            updateTabTitle(m_tabWidget->currentIndex());
        }
    }

    m_statusLabel->setText("AI: Done");

    spdlog::info("AI action '{}' applied: {}", parsed.action.toUtf8().toStdString(), parsed.explanation.toUtf8().toStdString());
}

void MainWindow::onAIError(const QString& error)
{
    m_inputBar->setEnabled(true);
    m_statusLabel->setText(QString("AI Error: %1").arg(error));
    m_chatHistory->updateLastAssistantMessage(QString("Error: %1").arg(error));
    spdlog::error("AI error: {}", error.toUtf8().toStdString());
}

// --- Bug 3: Session persistence ---

void MainWindow::saveCurrentSession()
{
    AppSession session;

    for (int i = 0; i < m_tabWidget->count(); ++i) {
        auto* canvas = qobject_cast<CanvasWidget*>(m_tabWidget->widget(i));
        auto* state = tabStateAt(i);
        if (!canvas || !state)
            continue;

        TabSession ts;
        ts.name = state->name;
        ts.filePath = state->filePath;
        ts.dirty = state->dirty;

        if (canvas->model()) {
            ts.diagramModel = canvas->model()->toJson();
        }

        // Serialize conversation history
        ts.chatHistory = state->conversationHistory;

        session.tabs.append(ts);
    }

    session.activeTabIndex = m_tabWidget->currentIndex();

    SessionManager::instance().saveSession(session);
}

void MainWindow::restoreSession()
{
    AppSession session = SessionManager::instance().loadSession();

    if (session.tabs.isEmpty())
        return;

    for (const auto& ts : session.tabs) {
        auto* canvas = new CanvasWidget(this);
        int index = m_tabWidget->addTab(canvas, ts.name);

        auto* state = new TabState();
        state->name = ts.name;
        state->filePath = ts.filePath;
        state->dirty = ts.dirty;
        state->conversationHistory = ts.chatHistory;

        // Restore diagram model from JSON
        if (!ts.diagramModel.isEmpty()) {
            auto model = DiagramModel::fromJson(ts.diagramModel);
            state->diagramTypeLocked = (model->nodeCount() > 0 ||
                model->diagramType() != DiagramModel::DiagramType::Generic);
            state->lockedDiagramType = model->diagramType();
            canvas->setModel(model);
            // Note: setModel() already triggers PlantUML re-render if plantumlSource is present.
            // No need to call setPlantUMLText() again (would cause double-render race).
        }

        m_tabStates.insert(index, state);

        // Connect dirtyChanged signal for dirty tracking
        connect(canvas, &CanvasWidget::dirtyChanged,
                this, &MainWindow::onCanvasDirtyChanged);

        updateTabTitle(index);
    }

    // Set active tab
    if (session.activeTabIndex >= 0 && session.activeTabIndex < m_tabWidget->count()) {
        m_tabWidget->setCurrentIndex(session.activeTabIndex);
    }

    // Track the highest untitled counter to avoid collisions
    for (const auto& ts : session.tabs) {
        if (ts.name.startsWith("Untitled-")) {
            bool ok = false;
            int num = ts.name.mid(9).toInt(&ok);
            if (ok && num > m_untitledCounter)
                m_untitledCounter = num;
        }
    }
    // Ensure counter starts above any restored or existing tabs
    if (m_untitledCounter == 0)
        m_untitledCounter = m_tabWidget->count();

    // Restore chat for active tab
    auto* state = currentTabState();
    if (state) {
        m_chatHistory->loadFromJsonArray(state->conversationHistory);
    }

    spdlog::info("Restored session with {} tabs", session.tabs.size());
}

void MainWindow::onAbout()
{
    QPixmap pixmap = QPixmap(":/icon.png").scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    QString aboutText = R"(
<h2 style='margin:0'>MindWeaver 1.0.0</h2>
<p style='color:#666'>AI-Powered Diagram Generator</p>
<p>MindWeaver uses AI to generate professional diagrams from natural language descriptions.</p>
<p>Supports: Class diagrams, Sequence diagrams, Flowcharts, Mind maps, ER diagrams, Architecture diagrams, and more.</p>
<p style='color:#888; font-size:11px'>Built with Qt 6 · Powered by PlantUML</p>
)";

    QMessageBox aboutBox(this);
    aboutBox.setWindowTitle("About MindWeaver");
    aboutBox.setIconPixmap(pixmap);
    aboutBox.setText(aboutText);
    aboutBox.setTextFormat(Qt::RichText);
    aboutBox.setStandardButtons(QMessageBox::Ok);
    aboutBox.exec();
}
