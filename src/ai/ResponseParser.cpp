#include "ResponseParser.h"

#include <QJsonDocument>
#include <QPointF>
#include <QRegularExpression>
#include <QUuid>
#include <spdlog/spdlog.h>

#include "model/Node.h"
#include "model/Edge.h"

QString ResponseParser::extractPlantUML(const QString& raw)
{
    // Try all PlantUML start tags: @startuml, @startmindmap, @startsalt, etc.
    QStringList startTags = {"@startuml", "@startmindmap", "@startsalt", "@startwbs", "@startgantt"};
    for (const auto& startTag : startTags) {
        QString endTag = startTag;
        endTag.replace("@start", "@end");
        QRegularExpression re(startTag + "\\s*\\n(.*?)" + endTag,
            QRegularExpression::DotMatchesEverythingOption);
        auto match = re.match(raw);
        if (match.hasMatch()) {
            return startTag + "\n" + match.captured(1).trimmed() + "\n" + endTag;
        }
    }
    return {};
}

QString ResponseParser::extractJson(const QString& raw)
{
    QString s = raw.trimmed();

    // If wrapped in markdown code fences, extract the inner content
    static QRegularExpression fenceRe("```(?:json)?\\s*\\n(.*?)```", QRegularExpression::DotMatchesEverythingOption);
    auto match = fenceRe.match(s);
    if (match.hasMatch()) {
        return match.captured(1).trimmed();
    }

    // Try to find a JSON object by matching braces
    int start = s.indexOf('{');
    if (start < 0) return s;

    int depth = 0;
    for (int i = start; i < s.size(); ++i) {
        if (s[i] == '{') depth++;
        else if (s[i] == '}') {
            depth--;
            if (depth == 0) {
                return s.mid(start, i - start + 1);
            }
        }
    }

    return s;
}

ParsedResponse ResponseParser::parse(const QString& rawContent)
{
    ParsedResponse result;

    // First, try to extract PlantUML text
    result.plantumlText = extractPlantUML(rawContent);

    // Also extract any explanation text outside of PlantUML blocks
    if (!result.plantumlText.isEmpty()) {
        // Look for explanation before or after the PlantUML block
        static QRegularExpression explainRe(
            QStringLiteral("(.*?)@start(?:uml|mindmap|salt|wbs|gantt)"),
            QRegularExpression::DotMatchesEverythingOption);
        auto explainMatch = explainRe.match(rawContent);
        if (explainMatch.hasMatch()) {
            QString before = explainMatch.captured(1).trimmed();
            // Take last non-empty line before @startuml as explanation
            if (!before.isEmpty()) {
                QStringList lines = before.split('\n');
                for (int i = lines.size() - 1; i >= 0; --i) {
                    QString line = lines[i].trimmed();
                    if (!line.isEmpty()) {
                        result.explanation = line;
                        break;
                    }
                }
            }
        }

        // If no explanation found before, look after @enduml
        if (result.explanation.isEmpty()) {
            int endUmlPos = rawContent.lastIndexOf(QStringLiteral("@enduml"));
            if (endUmlPos >= 0) {
                QString after = rawContent.mid(endUmlPos + 7).trimmed();
                if (!after.isEmpty()) {
                    result.explanation = after;
                }
            }
        }

        result.action = QStringLiteral("create");
        result.valid = true;
        return result;
    }

    // Fallback: try parsing as JSON (old format)
    QString jsonStr = extractJson(rawContent);

    QJsonParseError err;
    auto doc = QJsonDocument::fromJson(jsonStr.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError) {
        result.error = QString("JSON parse error: %1").arg(err.errorString());
        spdlog::warn("Response parse error: {}", err.errorString().toUtf8().toStdString());
        return result;
    }

    auto obj = doc.object();

    result.action = obj["action"].toString();
    result.explanation = obj["explanation"].toString();

    auto changes = obj["changes"].toObject();

    // Parse nodes
    result.nodes = changes["nodes"].toArray();

    // Parse edges
    result.edges = changes["edges"].toArray();

    // Parse removals
    auto removeNodes = changes["removeNodes"].toArray();
    for (const auto& id : removeNodes) {
        result.removeNodeIds.append(id.toString());
    }

    auto removeEdges = changes["removeEdges"].toArray();
    for (const auto& id : removeEdges) {
        result.removeEdgeIds.append(id.toString());
    }

    result.valid = true;
    return result;
}

void ResponseParser::applyToModel(const ParsedResponse& response, DiagramModel& model)
{
    // Remove edges first (before nodes, since removing nodes auto-removes edges)
    for (const auto& edgeId : response.removeEdgeIds) {
        model.removeEdge(edgeId);
    }

    // Remove nodes
    for (const auto& nodeId : response.removeNodeIds) {
        model.removeNode(nodeId);
    }

    // Add/update nodes
    for (const auto& nodeVal : response.nodes) {
        auto obj = nodeVal.toObject();

        QString id = obj["id"].toString();
        if (id.isEmpty())
            id = QUuid::createUuid().toString(QUuid::WithoutBraces);

        // Check if node already exists (update)
        auto existing = model.getNode(id);
        if (existing) {
            // Update existing node
            if (obj.contains("label"))
                existing->setLabel(obj["label"].toString());
            if (obj.contains("type"))
                existing->setType(Node::stringToType(obj["type"].toString()));
            if (obj.contains("x") || obj.contains("y")) {
                double x = obj.contains("x") ? obj["x"].toDouble() : existing->x();
                double y = obj.contains("y") ? obj["y"].toDouble() : existing->y();
                existing->setPosition(QPointF(x, y));
            }
            if (obj.contains("width"))
                existing->setWidth(obj["width"].toDouble());
            if (obj.contains("height"))
                existing->setHeight(obj["height"].toDouble());
            if (obj.contains("data")) {
                auto data = obj["data"].toObject();
                for (auto it = data.constBegin(); it != data.constEnd(); ++it) {
                    if (it.value().isArray()) {
                        QStringList items;
                        for (const auto& v : it.value().toArray())
                            items.append(v.toString());
                        if (it.key() == "attributes")
                            existing->setAttributes(items);
                        else if (it.key() == "methods")
                            existing->setMethods(items);
                        else
                            existing->setProperty(it.key(), items.join("\n"));
                    } else {
                        existing->setProperty(it.key(), it.value().toString());
                    }
                }
            }
            model.updateNodePosition(id, existing->position());
        } else {
            // Create new node
            auto nodeType = Node::stringToType(obj["type"].toString("generic"));
            auto node = std::make_shared<Node>(id, nodeType, obj["label"].toString());
            node->setPosition(QPointF(obj["x"].toDouble(0), obj["y"].toDouble(0)));
            if (obj.contains("width"))
                node->setWidth(obj["width"].toDouble());
            if (obj.contains("height"))
                node->setHeight(obj["height"].toDouble());
            if (obj.contains("data")) {
                auto data = obj["data"].toObject();
                for (auto it = data.constBegin(); it != data.constEnd(); ++it) {
                    if (it.value().isArray()) {
                        QStringList items;
                        for (const auto& v : it.value().toArray())
                            items.append(v.toString());
                        if (it.key() == "attributes")
                            node->setAttributes(items);
                        else if (it.key() == "methods")
                            node->setMethods(items);
                        else
                            node->setProperty(it.key(), items.join("\n"));
                    } else {
                        node->setProperty(it.key(), it.value().toString());
                    }
                }
            }
            model.addNode(node);
        }
    }

    // Add/update edges
    for (const auto& edgeVal : response.edges) {
        auto obj = edgeVal.toObject();

        QString id = obj["id"].toString();
        if (id.isEmpty())
            id = QUuid::createUuid().toString(QUuid::WithoutBraces);

        auto existing = model.getEdge(id);
        if (existing) {
            if (obj.contains("source"))
                existing->setSourceId(obj["source"].toString());
            if (obj.contains("target"))
                existing->setTargetId(obj["target"].toString());
            if (obj.contains("type"))
                existing->setType(Edge::stringToType(obj["type"].toString()));
            if (obj.contains("label"))
                existing->setLabel(obj["label"].toString());
        } else {
            auto edgeType = Edge::stringToType(obj["type"].toString("generic"));
            auto edge = std::make_shared<Edge>(
                id,
                obj["source"].toString(),
                obj["target"].toString(),
                edgeType,
                obj["label"].toString());
            model.addEdge(edge);
        }
    }

    spdlog::info("Applied response: action={}, +{} nodes, +{} edges, -{} nodes, -{} edges",
                 response.action.toStdString(),
                 response.nodes.size(),
                 response.edges.size(),
                 response.removeNodeIds.size(),
                 response.removeEdgeIds.size());
}
