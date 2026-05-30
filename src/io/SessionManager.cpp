#include "SessionManager.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QStandardPaths>
#include <spdlog/spdlog.h>

SessionManager& SessionManager::instance()
{
    static SessionManager mgr;
    return mgr;
}

QString SessionManager::sessionFilePath() const
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/.mindweaver";
    QDir().mkpath(dir);
    return dir + "/session.json";
}

AppSession SessionManager::loadSession() const
{
    AppSession session;
    QString path = sessionFilePath();

    QFile file(path);
    if (!file.exists()) {
        spdlog::info("No session file found, starting fresh");
        return session;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        spdlog::warn("Cannot open session file: {}", path.toUtf8().toStdString());
        return session;
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        spdlog::warn("Invalid session file: {}", parseError.errorString().toUtf8().toStdString());
        return session;
    }

    QJsonObject root = doc.object();
    session.activeTabIndex = root["activeTabIndex"].toInt(0);

    QJsonArray tabsArr = root["tabs"].toArray();
    for (const auto& tabVal : tabsArr) {
        QJsonObject tabObj = tabVal.toObject();
        TabSession ts;
        ts.name = tabObj["name"].toString("Untitled");
        ts.filePath = tabObj["filePath"].toString();
        ts.diagramModel = tabObj["diagramModel"].toObject();
        ts.chatHistory = tabObj["chatHistory"].toArray();
        ts.dirty = tabObj["dirty"].toBool(false);
        session.tabs.append(ts);
    }

    spdlog::info("Loaded session with {} tabs", session.tabs.size());
    return session;
}

void SessionManager::saveSession(const AppSession& session) const
{
    QString path = sessionFilePath();

    QJsonObject root;
    root["activeTabIndex"] = session.activeTabIndex;

    QJsonArray tabsArr;
    for (const auto& tab : session.tabs) {
        QJsonObject tabObj;
        tabObj["name"] = tab.name;
        tabObj["filePath"] = tab.filePath;
        tabObj["diagramModel"] = tab.diagramModel;
        tabObj["chatHistory"] = tab.chatHistory;
        tabObj["dirty"] = tab.dirty;
        tabsArr.append(tabObj);
    }
    root["tabs"] = tabsArr;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        spdlog::error("Cannot save session file: {}", path.toUtf8().toStdString());
        return;
    }

    QJsonDocument doc(root);
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();

    spdlog::info("Session saved ({} tabs)", session.tabs.size());
}
