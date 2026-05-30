#pragma once

#include <QObject>
#include <QString>
#include <QHash>
#include <QJsonObject>
#include <memory>

#include "Node.h"
#include "Edge.h"

class DiagramModel : public QObject {
    Q_OBJECT

public:
    enum class DiagramType {
        ClassDiagram,
        SequenceDiagram,
        MindMap,
        FlowChart,
        ActivityDiagram,
        ERDiagram,
        ArchitectureDiagram,
        Generic
    };

    explicit DiagramModel(QObject* parent = nullptr);
    ~DiagramModel() override = default;

    // Canvas identity
    QString canvasId() const { return m_canvasId; }
    void setCanvasId(const QString& id) { m_canvasId = id; }

    QString canvasName() const { return m_canvasName; }
    void setCanvasName(const QString& name) { m_canvasName = name; }

    DiagramType diagramType() const { return m_diagramType; }
    void setDiagramType(DiagramType type) { m_diagramType = type; }

    // Node operations
    void addNode(std::shared_ptr<Node> node);
    void removeNode(const QString& nodeId);
    std::shared_ptr<Node> getNode(const QString& nodeId) const;
    const QHash<QString, std::shared_ptr<Node>>& nodes() const { return m_nodes; }
    int nodeCount() const { return m_nodes.size(); }

    // Edge operations
    void addEdge(std::shared_ptr<Edge> edge);
    void removeEdge(const QString& edgeId);
    std::shared_ptr<Edge> getEdge(const QString& edgeId) const;
    const QHash<QString, std::shared_ptr<Edge>>& edges() const { return m_edges; }
    int edgeCount() const { return m_edges.size(); }

    // Update operations
    void updateNodePosition(const QString& nodeId, const QPointF& pos);
    void updateNodeLabel(const QString& nodeId, const QString& label);

    // PlantUML source
    QString plantumlSource() const { return m_plantumlSource; }
    void setPlantumlSource(const QString& source) { m_plantumlSource = source; }

    // Clear
    void clear();

    // Serialization
    QJsonObject toJson() const;
    static std::shared_ptr<DiagramModel> fromJson(const QJsonObject& json);

    // Utility
    static QString diagramTypeToString(DiagramType type);
    static DiagramType stringToDiagramType(const QString& str);

signals:
    void nodeAdded(const QString& nodeId);
    void nodeRemoved(const QString& nodeId);
    void nodeUpdated(const QString& nodeId);
    void edgeAdded(const QString& edgeId);
    void edgeRemoved(const QString& edgeId);
    void modelCleared();

private:
    QString m_canvasId;
    QString m_canvasName;
    DiagramType m_diagramType = DiagramType::Generic;

    QHash<QString, std::shared_ptr<Node>> m_nodes;
    QHash<QString, std::shared_ptr<Edge>> m_edges;

    QString m_plantumlSource;
};
