#include "PromptBuilder.h"

#include <QJsonDocument>

QString PromptBuilder::responseSchemaInstruction()
{
    return R"(
You MUST respond with PlantUML syntax wrapped in @startuml / @enduml tags.

Format:
@startuml
(PlantUML diagram content here)
@enduml

You may include a brief explanation BEFORE the @startuml block.

Rules:
- Always wrap the diagram in @startuml and @enduml.
- Use correct PlantUML syntax for the requested diagram type.
- Make diagrams clear, well-structured, and complete.
- Include all relevant elements and relationships.
- Use meaningful labels and names.
- If updating an existing diagram, output the COMPLETE updated PlantUML.
- Respond ONLY with the explanation (optional) and the @startuml...@enduml block.
)";
}

QString PromptBuilder::systemPrompt(DiagramModel::DiagramType diagramType)
{
    QString base = QString(
        "You are MindWeaver, an AI diagram generation engine. "
        "You generate diagrams using PlantUML syntax based on user instructions.\n\n"
        "Current diagram type: %1\n\n"
    ).arg(DiagramModel::diagramTypeToString(diagramType));

    base += responseSchemaInstruction();

    // Type-specific PlantUML guidance
    switch (diagramType) {
    case DiagramModel::DiagramType::ClassDiagram:
        base += "\n\nClass diagram guidance:\n"
                "- Start with empty line or 'skinparam' settings.\n"
                "- Use 'class', 'interface', 'enum' keywords to define types.\n"
                "- Define class members: 'class ClassName { field : Type method() : ReturnType }'.\n"
                "- Use arrows for relationships: '<|--' (inheritance), '*--' (composition), "
                "'o--' (aggregation), '..>' (dependency), '--' (association), '..|>' (implementation).\n"
                "- Add labels to relationships with ':' after the arrow, e.g., 'A --> B : uses'.\n"
                "- Use visibility markers: + (public), - (private), # (protected).";
        break;
    case DiagramModel::DiagramType::SequenceDiagram:
        base += "\n\nSequence diagram guidance:\n"
                "- Use 'actor' or 'participant' to declare participants.\n"
                "- Use '->' for synchronous messages, '-->' for return messages, '->>' for asynchronous.\n"
                "- Use 'activate' / 'deactivate' for lifeline activation bars.\n"
                "- Use 'note over' for notes spanning participants.\n"
                "- Use 'alt', 'opt', 'loop', 'par' for interaction frames.\n"
                "- Example: 'Alice -> Bob: Hello()'";
        break;
    case DiagramModel::DiagramType::FlowChart:
        base += "\n\nFlowchart / Activity diagram guidance:\n"
                "- Use 'start' and 'stop' keywords.\n"
                "- Use ':Action text;' for activity nodes.\n"
                "- Use 'if (...) then' / 'else' / 'endif' for decisions.\n"
                "- Use '->' for transitions.\n"
                "- Use 'fork' / 'end fork' for parallel activities.\n"
                "- Use 'repeat' / 'repeatwhile' for loops.\n"
                "- Use 'while (...) is (...) / endwhile' for while loops.";
        break;
    case DiagramModel::DiagramType::MindMap:
        base += "\n\nMind map guidance:\n"
                "- Use '@startmindmap' and '@endmindmap' instead of @startuml.\n"
                "- Use '*' for root topic, '**' for first-level branches, '***' for second-level, etc.\n"
                "- Add '_ text' on the left side for left branches.\n"
                "- Example:\n"
                "  * Central Topic\n"
                "  ** Branch 1\n"
                "  *** Sub-branch 1.1\n"
                "  ** Branch 2\n"
                "  * Left Branch\n"
                "  ** Sub-item";
        break;
    case DiagramModel::DiagramType::ERDiagram:
        base += "\n\nER diagram guidance:\n"
                "- Use 'entity' keyword to define entities.\n"
                "- Define attributes inside entity braces: 'entity Name { field : type }'.\n"
                "- Use '||--||' for one-to-one, '||--|{' for one-to-many, '}|--|{' for many-to-many.\n"
                "- Use '||--o|' for one-to-zero-or-one, '||--o{' for one-to-zero-or-many.\n"
                "- Add relationship labels with ':' after the line, e.g., 'A ||--|{ B : contains'.";
        break;
    case DiagramModel::DiagramType::ArchitectureDiagram:
        base += "\n\nArchitecture / component diagram guidance:\n"
                "- Use 'component', 'package', 'node', 'database', 'cloud' keywords.\n"
                "- Use 'interface' to define interfaces.\n"
                "- Use '[' and ']' for simple component shorthand.\n"
                "- Use arrows: '-->' for dependency, '..>' for dashed dependency, '--' for association.\n"
                "- Use 'note left of', 'note right of' for annotations.\n"
                "- Group with 'package' or 'rectangle' with labels.";
        break;
    case DiagramModel::DiagramType::ActivityDiagram:
        base += "\n\nActivity diagram guidance:\n"
                "- Use 'start' and 'stop' keywords.\n"
                "- Use ':Action text;' for activity nodes.\n"
                "- Use 'if (...) then' / 'else' / 'endif' for conditions.\n"
                "- Use 'fork' / 'end fork' for parallel flows.\n"
                "- Use 'partition' to group activities.\n"
                "- Use swimlanes with '|' character.";
        break;
    default:
        base += "\n\nGeneral diagram guidance: Use appropriate PlantUML syntax for the diagram. "
                "If unsure, use a simple activity or component diagram.";
        break;
    }

    return base;
}

QJsonObject PromptBuilder::canvasContext(const DiagramModel& model)
{
    QJsonObject ctx;
    ctx["diagramType"] = DiagramModel::diagramTypeToString(model.diagramType());
    ctx["nodeCount"] = model.nodeCount();
    ctx["edgeCount"] = model.edgeCount();

    // Include current PlantUML source if available
    if (!model.plantumlSource().isEmpty()) {
        ctx["currentPlantUML"] = model.plantumlSource();
    }

    QJsonArray nodesArr;
    for (auto it = model.nodes().constBegin(); it != model.nodes().constEnd(); ++it) {
        nodesArr.append(it.value()->toJson());
    }
    ctx["nodes"] = nodesArr;

    QJsonArray edgesArr;
    for (auto it = model.edges().constBegin(); it != model.edges().constEnd(); ++it) {
        edgesArr.append(it.value()->toJson());
    }
    ctx["edges"] = edgesArr;

    return ctx;
}

QJsonArray PromptBuilder::buildMessages(
    const QString& userInstruction,
    DiagramModel::DiagramType diagramType,
    const QJsonObject& currentCanvasState,
    const QJsonArray& history)
{
    QJsonArray messages;

    // System prompt
    QJsonObject sysMsg;
    sysMsg["role"] = "system";
    sysMsg["content"] = systemPrompt(diagramType);
    messages.append(sysMsg);

    // History (previous exchanges)
    for (const auto& item : history) {
        messages.append(item);
    }

    // If there's existing PlantUML source, provide it as context
    QString currentPlantUML = currentCanvasState.value("currentPlantUML").toString();
    if (!currentPlantUML.isEmpty()) {
        QJsonObject contextMsg;
        contextMsg["role"] = "user";
        contextMsg["content"] = QString("Current diagram (PlantUML):\n```\n%1\n```\n\nUser instruction: %2")
            .arg(currentPlantUML)
            .arg(userInstruction);
        messages.append(contextMsg);
    } else if (currentCanvasState.value("nodeCount").toInt() > 0) {
        // Fallback for old-format canvas state
        QJsonObject contextMsg;
        contextMsg["role"] = "user";
        contextMsg["content"] = QString("Current canvas state:\n```json\n%1\n```\n\nUser instruction: %2")
            .arg(QString::fromUtf8(QJsonDocument(currentCanvasState).toJson(QJsonDocument::Compact)))
            .arg(userInstruction);
        messages.append(contextMsg);
    } else {
        QJsonObject userMsg;
        userMsg["role"] = "user";
        userMsg["content"] = userInstruction;
        messages.append(userMsg);
    }

    return messages;
}
