#pragma once

#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <QList>
#include <optional>

struct TabSession {
    QString name;
    QString filePath;
    QJsonObject diagramModel;
    QJsonArray chatHistory;
    bool dirty = false;
};

struct AppSession {
    QList<TabSession> tabs;
    int activeTabIndex = 0;
};

class SessionManager {
public:
    static SessionManager& instance();

    // Load/save the full session from/to ~/.mindweaver/session.json
    AppSession loadSession() const;
    void saveSession(const AppSession& session) const;

    // Convenience: get the session file path
    QString sessionFilePath() const;

private:
    SessionManager() = default;
};
