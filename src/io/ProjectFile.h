#pragma once

#include <QString>
#include <QJsonObject>
#include <optional>

class ProjectFile {
public:
    struct Result {
        bool success = false;
        QJsonObject data;
        QString error;
    };

    // Load a .mw file and return the result
    static Result load(const QString& filePath);

    // Save JSON content to a .mw file, return error string on failure
    static std::optional<QString> save(const QString& filePath, const QJsonObject& data);
};
