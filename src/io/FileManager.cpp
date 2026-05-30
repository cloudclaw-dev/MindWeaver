#include "FileManager.h"

#include "ProjectFile.h"
#include "model/DiagramModel.h"

#include <QJsonArray>
#include <spdlog/spdlog.h>

FileManager::LoadResult FileManager::loadProject(const QString& filePath)
{
    auto result = ProjectFile::load(filePath);
    if (!result.success)
        return {false, {}, result.error};

    QJsonObject root = result.data;

    ProjectData data;
    data.version = root["version"].toString("1.0");
    data.name = root["name"].toString("Untitled");

    if (!root.contains("canvases") || !root["canvases"].isArray()) {
        return {false, {}, "Invalid project file: missing 'canvases' array"};
    }

    QJsonArray canvases = root["canvases"].toArray();
    for (const auto& val : canvases) {
        QJsonObject canvasObj = val.toObject();
        QString canvasId = canvasObj["id"].toString();
        auto model = DiagramModel::fromJson(canvasObj);
        data.canvases.emplace_back(canvasId, model);
    }

    spdlog::info("Loaded project: {} ({} canvases)",
                 data.name.toStdString(), data.canvases.size());

    return {true, data, {}};
}

std::optional<QString> FileManager::saveProject(const QString& filePath, const ProjectData& data)
{
    QJsonObject root;
    root["version"] = data.version;
    root["name"] = data.name;

    QJsonArray canvases;
    for (const auto& [canvasId, model] : data.canvases) {
        QJsonObject canvasObj = model->toJson();
        canvasObj["id"] = canvasId;
        canvases.append(canvasObj);
    }
    root["canvases"] = canvases;

    auto err = ProjectFile::save(filePath, root);
    if (err.has_value())
        return err;

    spdlog::info("Saved project: {} -> {} ({} canvases)",
                 data.name.toStdString(), filePath.toStdString(),
                 data.canvases.size());

    return std::nullopt;
}
