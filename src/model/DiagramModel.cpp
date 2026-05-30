#include "DiagramModel.h"

#include <QUuid>

DiagramModel::DiagramModel(QObject* parent)
    : QObject(parent)
    , m_canvasId(QUuid::createUuid().toString(QUuid::WithoutBraces))
{
}

void DiagramModel::addNode(std::shared_ptr<Node> node)
{
    m_nodes[node->id()] = node;
    emit nodeAdded(node->id());
}

void DiagramModel::removeNode(const QString& nodeId)
{
    // Remove edges connected to this node
    QList<QString> edgesToRemove;
    for (auto it = m_edges.constBegin(); it != m_edges.constEnd(); ++it) {
        if (it.value()->sourceId() == nodeId || it.value()->targetId() == nodeId) {
            edgesToRemove.append(it.key());
        }
    }
    for (const auto& edgeId : edgesToRemove) {
        m_edges.remove(edgeId);
        emit edgeRemoved(edgeId);
    }

    m_nodes.remove(nodeId);
    emit nodeRemoved(nodeId);
}

std::shared_ptr<Node> DiagramModel::getNode(const QString& nodeId) const
{
    return m_nodes.value(nodeId);
}

void DiagramModel::addEdge(std::shared_ptr<Edge> edge)
{
    m_edges[edge->id()] = edge;
    emit edgeAdded(edge->id());
}

void DiagramModel::removeEdge(const QString& edgeId)
{
    m_edges.remove(edgeId);
    emit edgeRemoved(edgeId);
}

std::shared_ptr<Edge> DiagramModel::getEdge(const QString& edgeId) const
{
    return m_edges.value(edgeId);
}

void DiagramModel::updateNodePosition(const QString& nodeId, const QPointF& pos)
{
    auto node = m_nodes.value(nodeId);
    if (node) {
        node->setPosition(pos);
        emit nodeUpdated(nodeId);
    }
}

void DiagramModel::updateNodeLabel(const QString& nodeId, const QString& label)
{
    auto node = m_nodes.value(nodeId);
    if (node) {
        node->setLabel(label);
        emit nodeUpdated(nodeId);
    }
}

void DiagramModel::clear()
{
    m_nodes.clear();
    m_edges.clear();
    emit modelCleared();
}

QJsonObject DiagramModel::toJson() const
{
    QJsonObject obj;
    obj["id"] = m_canvasId;
    obj["name"] = m_canvasName;
    obj["type"] = diagramTypeToString(m_diagramType);

    QJsonArray nodesArray;
    for (auto it = m_nodes.constBegin(); it != m_nodes.constEnd(); ++it) {
        nodesArray.append(it.value()->toJson());
    }
    obj["nodes"] = nodesArray;

    QJsonArray edgesArray;
    for (auto it = m_edges.constBegin(); it != m_edges.constEnd(); ++it) {
        edgesArray.append(it.value()->toJson());
    }
    obj["edges"] = edgesArray;

    if (!m_plantumlSource.isEmpty())
        obj["plantumlSource"] = m_plantumlSource;

    return obj;
}

std::shared_ptr<DiagramModel> DiagramModel::fromJson(const QJsonObject& json)
{
    auto model = std::make_shared<DiagramModel>();
    model->setCanvasId(json["id"].toString());
    model->setCanvasName(json["name"].toString());
    model->setDiagramType(stringToDiagramType(json["type"].toString("generic")));
    model->setPlantumlSource(json["plantumlSource"].toString());

    QJsonArray nodesArray = json["nodes"].toArray();
    for (const auto& nodeVal : nodesArray) {
        auto node = Node::fromJson(nodeVal.toObject());
        model->m_nodes[node->id()] = node;
    }

    QJsonArray edgesArray = json["edges"].toArray();
    for (const auto& edgeVal : edgesArray) {
        auto edge = Edge::fromJson(edgeVal.toObject());
        model->m_edges[edge->id()] = edge;
    }

    return model;
}

QString DiagramModel::diagramTypeToString(DiagramType type)
{
    switch (type) {
        case DiagramType::ClassDiagram:       return "class_diagram";
        case DiagramType::SequenceDiagram:    return "sequence_diagram";
        case DiagramType::MindMap:            return "mind_map";
        case DiagramType::FlowChart:          return "flow_chart";
        case DiagramType::ActivityDiagram:    return "activity_diagram";
        case DiagramType::ERDiagram:          return "er_diagram";
        case DiagramType::ArchitectureDiagram: return "architecture_diagram";
        case DiagramType::Generic:            return "generic";
    }
    return "generic";
}

DiagramModel::DiagramType DiagramModel::stringToDiagramType(const QString& str)
{
    if (str == "class_diagram")       return DiagramType::ClassDiagram;
    if (str == "sequence_diagram")    return DiagramType::SequenceDiagram;
    if (str == "mind_map")            return DiagramType::MindMap;
    if (str == "flow_chart")          return DiagramType::FlowChart;
    if (str == "activity_diagram")    return DiagramType::ActivityDiagram;
    if (str == "er_diagram")          return DiagramType::ERDiagram;
    if (str == "architecture_diagram") return DiagramType::ArchitectureDiagram;
    return DiagramType::Generic;
}
