#pragma once

#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <memory>

#include "model/DiagramModel.h"

struct ParsedResponse {
    QString action;       // create, update, delete, layout, export
    QJsonArray nodes;     // Nodes to add/update
    QJsonArray edges;     // Edges to add/update
    QStringList removeNodeIds;
    QStringList removeEdgeIds;
    QString explanation;
    QString plantumlText; // Extracted PlantUML text (between @startuml and @enduml)
    bool valid{false};
    QString error;
};

class ResponseParser {
public:
    // Parse the raw AI response string into a structured response
    static ParsedResponse parse(const QString& rawContent);

    // Apply a parsed response to a DiagramModel
    static void applyToModel(const ParsedResponse& response, DiagramModel& model);

private:
    // Extract JSON from a string that may contain markdown fences
    static QString extractJson(const QString& raw);

    // Extract PlantUML text (between @startuml and @enduml) from raw response
    static QString extractPlantUML(const QString& raw);
};
