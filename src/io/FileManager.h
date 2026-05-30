#pragma once

#include <QString>
#include <QJsonObject>
#include <QList>
#include <memory>
#include <optional>

class DiagramModel;

class FileManager {
public:
    struct ProjectData {
        QString name;
        QString version = "1.0";
        QList<std::pair<QString, std::shared_ptr<DiagramModel>>> canvases;
    };

    struct LoadResult {
        bool success = false;
        ProjectData data;
        QString error;
    };

    LoadResult loadProject(const QString& filePath);
    std::optional<QString> saveProject(const QString& filePath, const ProjectData& data);
};
