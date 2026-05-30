#pragma once

#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <memory>

class Node;

class NodeGraphicsItem : public QGraphicsRectItem {
public:
    explicit NodeGraphicsItem(std::shared_ptr<Node> node, QGraphicsItem* parent = nullptr);
    ~NodeGraphicsItem() override = default;

    void updateFromData();
    std::shared_ptr<Node> nodeData() const { return m_node; }

    QRectF nodeRect() const;

protected:
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent* event) override;

private:
    void setupAppearance();

    std::shared_ptr<Node> m_node;
    QGraphicsTextItem* m_labelItem = nullptr;
};
