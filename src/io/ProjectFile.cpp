#include "ProjectFile.h"

#include <QFile>
#include <QJsonDocument>
#include <spdlog/spdlog.h>

ProjectFile::Result ProjectFile::load(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString err = QString("Cannot open file: %1").arg(filePath);
        spdlog::error("{}", err.toUtf8().toStdString());
        return {false, {}, err};
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        QString err = QString("JSON parse error at offset %1: %2")
                          .arg(parseError.offset)
                          .arg(parseError.errorString());
        spdlog::error("{}", err.toUtf8().toStdString());
        return {false, {}, err};
    }

    if (!doc.isObject()) {
        return {false, {}, "Invalid project file: root is not an object"};
    }

    spdlog::info("Loaded project file: {}", filePath.toUtf8().toStdString());
    return {true, doc.object(), {}};
}

std::optional<QString> ProjectFile::save(const QString& filePath, const QJsonObject& data)
{
    QJsonDocument doc(data);
    QByteArray json = doc.toJson(QJsonDocument::Indented);

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QString err = QString("Cannot open file for writing: %1").arg(filePath);
        spdlog::error("{}", err.toUtf8().toStdString());
        return err;
    }

    file.write(json);
    file.close();

    spdlog::info("Saved project file: {}", filePath.toUtf8().toStdString());
    return std::nullopt;
}
