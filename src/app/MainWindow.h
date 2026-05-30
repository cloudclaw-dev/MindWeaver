#pragma once

#include <QMainWindow>
#include <QTabWidget>
#include <QLabel>
#include <QMenuBar>
#include <QStatusBar>
#include <QToolBar>
#include <QAction>
#include <QString>
#include <QJsonArray>
#include <QCloseEvent>

#include "CanvasWidget.h"
#include "InputBar.h"
#include "ChatHistory.h"
#include "io/FileManager.h"
#include "io/SessionManager.h"
#include "ai/AIClient.h"
#include "ai/AIConfig.h"

// Per-tab state tracking
struct TabState {
    QString name;                  // Display name (without * prefix)
    QString filePath;              // Associated save file path (empty if unsaved)
    QJsonArray conversationHistory; // Per-tab AI conversation history
    bool dirty = false;            // Unsaved changes indicator
    bool diagramTypeLocked = false; // Whether diagram type has been locked
    DiagramModel::DiagramType lockedDiagramType = DiagramModel::DiagramType::Generic;
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onNewFile();
    void onOpenFile();
    void onSaveFile();
    void onSaveFileAs();
    void onInputSubmitted(const QString& text);
    void onTabChanged(int index);
    void onTabCloseRequested(int index);
    void onAISettings();
    void onAIChunkReceived(const QString& partial);
    void onAICompleted(const QString& fullContent);
    void onAIError(const QString& error);
    void onCanvasDirtyChanged(bool dirty);
    void onAbout();

private:
    void setupMenuBar();
    void setupToolBar();
    void setupCentralWidget();
    void setupStatusBar();
    void connectSignals();
    void addNewCanvas(const QString& name = "Untitled");
    void saveToFile(const QString& filePath);

    CanvasWidget* currentCanvas() const;
    TabState* currentTabState();
    TabState* tabStateAt(int index);

    void markDirty(int index);
    void markClean(int index);
    void updateTabTitle(int index);

    void saveCurrentSession();
    void restoreSession();

    int m_untitledCounter = 0;

    QTabWidget* m_tabWidget = nullptr;
    InputBar* m_inputBar = nullptr;
    ChatHistory* m_chatHistory = nullptr;
    QLabel* m_statusLabel = nullptr;

    FileManager m_fileManager;

    // Per-tab state, indexed by tab position
    QList<TabState*> m_tabStates;

    // AI pipeline
    AIClient* m_aiClient = nullptr;
    QString m_streamingContent;
};
