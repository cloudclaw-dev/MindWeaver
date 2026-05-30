#pragma once

#include <QGraphicsPathItem>
#include <memory>

class Edge;
class NodeGraphicsItem;

class EdgeGraphicsItem : public QGraphicsPathItem {
public:
    EdgeGraphicsItem(std::shared_ptr<Edge> edge,
                     NodeGraphicsItem* sourceItem,
                     NodeGraphicsItem* targetItem,
                     QGraphicsItem* parent = nullptr);
    ~EdgeGraphicsItem() override = default;

    void updatePath();
    std::shared_ptr<Edge> edgeData() const { return m_edge; }

protected:
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;

private:
    QPointF getConnectionPoint(NodeGraphicsItem* item, const QPointF& targetCenter) const;
    void drawArrowHead(QPainter* painter, const QPointF& start, const QPointF& end);

    std::shared_ptr<Edge> m_edge;
    NodeGraphicsItem* m_sourceItem = nullptr;
    NodeGraphicsItem* m_targetItem = nullptr;
};
