#pragma once

#include <QString>
#include <QJsonArray>
#include <QJsonObject>

#include "model/DiagramModel.h"

class PromptBuilder {
public:
    // Build the full messages array for the AI request
    static QJsonArray buildMessages(
        const QString& userInstruction,
        DiagramModel::DiagramType diagramType,
        const QJsonObject& currentCanvasState,
        const QJsonArray& history
    );

    // Get the system prompt for a given diagram type
    static QString systemPrompt(DiagramModel::DiagramType diagramType);

    // Serialize current canvas state to JSON context
    static QJsonObject canvasContext(const DiagramModel& model);

    // Get the JSON schema instruction for AI responses
    static QString responseSchemaInstruction();
};
