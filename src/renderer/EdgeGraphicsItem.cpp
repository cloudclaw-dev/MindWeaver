#include "EdgeGraphicsItem.h"

#include "model/Edge.h"
#include "NodeGraphicsItem.h"

#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <cmath>

EdgeGraphicsItem::EdgeGraphicsItem(std::shared_ptr<Edge> edge,
                                   NodeGraphicsItem* sourceItem,
                                   NodeGraphicsItem* targetItem,
                                   QGraphicsItem* parent)
    : QGraphicsPathItem(parent)
    , m_edge(edge)
    , m_sourceItem(sourceItem)
    , m_targetItem(targetItem)
{
    setFlag(QGraphicsItem::ItemIsSelectable, true);
    setZValue(-1); // Edges behind nodes
    updatePath();
}

void EdgeGraphicsItem::updatePath()
{
    if (!m_sourceItem || !m_targetItem)
        return;

    QPointF sourceCenter = m_sourceItem->pos() + m_sourceItem->nodeRect().center();
    QPointF targetCenter = m_targetItem->pos() + m_targetItem->nodeRect().center();

    QPointF startPt = getConnectionPoint(m_sourceItem, targetCenter);
    QPointF endPt = getConnectionPoint(m_targetItem, sourceCenter);

    QPainterPath path;
    path.moveTo(startPt);

    // For inheritance/implementation, use straight lines
    // For others, use a slight curve
    qreal dx = endPt.x() - startPt.x();
    qreal dy = endPt.y() - startPt.y();
    qreal dist = std::sqrt(dx * dx + dy * dy);

    if (dist < 1.0) {
        path.lineTo(endPt);
    } else {
        // Slight bezier curve for visual appeal
        QPointF midPoint = (startPt + endPt) / 2.0;
        QPointF ctrl1(midPoint.x(), startPt.y());
        QPointF ctrl2(midPoint.x(), endPt.y());
        path.cubicTo(ctrl1, ctrl2, endPt);
    }

    setPath(path);

    // Set pen style based on edge type
    QColor color(100, 100, 120);
    Qt::PenStyle style = Qt::SolidLine;
    qreal width = 1.5;

    if (m_edge) {
        switch (m_edge->type()) {
            case Edge::Type::Dependency:
                style = Qt::DashLine;
                break;
            case Edge::Type::Implementation:
                style = Qt::DashLine;
                break;
            case Edge::Type::Association:
                width = 1.5;
                break;
            case Edge::Type::Inheritance:
                width = 2.0;
                break;
            case Edge::Type::Composition:
                width = 2.0;
                color = QColor(60, 60, 80);
                break;
            case Edge::Type::Aggregation:
                width = 1.8;
                break;
            case Edge::Type::Flow:
                color = QColor(70, 130, 200);
                break;
            case Edge::Type::Message:
                style = Qt::DashLine;
                color = QColor(70, 130, 200);
                break;
            default:
                break;
        }
    }

    QPen pen(color, width, style);
    pen.setCapStyle(Qt::RoundCap);
    setPen(pen);
}

QPointF EdgeGraphicsItem::getConnectionPoint(NodeGraphicsItem* item, const QPointF& targetCenter) const
{
    if (!item)
        return QPointF();

    QRectF rect = item->nodeRect();
    QPointF itemCenter = item->pos() + rect.center();

    qreal dx = targetCenter.x() - itemCenter.x();
    qreal dy = targetCenter.y() - itemCenter.y();

    if (dx == 0 && dy == 0)
        return itemCenter;

    qreal hw = rect.width() / 2.0;
    qreal hh = rect.height() / 2.0;

    // Calculate intersection with rect boundary
    qreal absDx = std::abs(dx);
    qreal absDy = std::abs(dy);

    qreal scale;
    if (absDx * hh > absDy * hw)
        scale = hw / absDx;
    else
        scale = hh / absDy;

    return itemCenter + QPointF(dx * scale, dy * scale);
}

void EdgeGraphicsItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    painter->setRenderHint(QPainter::Antialiasing);

    QPen pen = this->pen();
    if (isSelected()) {
        pen.setColor(QColor(50, 120, 220));
        pen.setWidth(pen.widthF() + 1.0);
    }
    painter->setPen(pen);
    painter->drawPath(path());

    // Draw arrow head at the end
    if (m_edge && m_sourceItem && m_targetItem) {
        QPointF sourceCenter = m_sourceItem->pos() + m_sourceItem->nodeRect().center();
        QPointF targetCenter = m_targetItem->pos() + m_targetItem->nodeRect().center();
        QPointF endPt = getConnectionPoint(m_targetItem, sourceCenter);
        QPointF startPt = getConnectionPoint(m_sourceItem, targetCenter);

        drawArrowHead(painter, startPt, endPt);
    }

    // Draw label
    if (m_edge && !m_edge->label().isEmpty()) {
        QPointF mid = path().pointAtPercent(0.5);
        QRectF textRect(mid.x() - 50, mid.y() - 12, 100, 20);

        painter->setPen(QColor(80, 80, 100));
        painter->setFont(QFont("Segoe UI", 9));
        painter->drawText(textRect, Qt::AlignCenter, m_edge->label());
    }
}

void EdgeGraphicsItem::drawArrowHead(QPainter* painter, const QPointF& start, const QPointF& end)
{
    if (!m_edge)
        return;

    qreal dx = end.x() - start.x();
    qreal dy = end.y() - start.y();
    qreal angle = std::atan2(dy, dx);

    const qreal arrowSize = 12.0;

    QPointF p1 = end - QPointF(std::cos(angle - M_PI / 6) * arrowSize,
                                std::sin(angle - M_PI / 6) * arrowSize);
    QPointF p2 = end - QPointF(std::cos(angle + M_PI / 6) * arrowSize,
                                std::sin(angle + M_PI / 6) * arrowSize);

    QPen pen = painter->pen();
    painter->setPen(Qt::NoPen);

    switch (m_edge->type()) {
        case Edge::Type::Inheritance:
        case Edge::Type::Implementation: {
            // Hollow triangle arrowhead
            painter->setBrush(QBrush(Qt::white));
            painter->drawPolygon(QPolygonF() << end << p1 << p2);
            painter->setPen(pen);
            painter->drawPolygon(QPolygonF() << end << p1 << p2);
            break;
        }
        case Edge::Type::Composition: {
            // Filled diamond
            QPointF mid1 = (end + p1) / 2.0;
            QPointF mid2 = (end + p2) / 2.0;
            QPointF back = end - QPointF(std::cos(angle) * arrowSize * 1.5,
                                          std::sin(angle) * arrowSize * 1.5);
            painter->setBrush(QBrush(pen.color()));
            painter->drawPolygon(QPolygonF() << end << mid1 << back << mid2);
            break;
        }
        case Edge::Type::Aggregation: {
            // Hollow diamond
            QPointF mid1 = (end + p1) / 2.0;
            QPointF mid2 = (end + p2) / 2.0;
            QPointF back = end - QPointF(std::cos(angle) * arrowSize * 1.5,
                                          std::sin(angle) * arrowSize * 1.5);
            painter->setBrush(QBrush(Qt::white));
            painter->drawPolygon(QPolygonF() << end << mid1 << back << mid2);
            painter->setPen(pen);
            painter->drawPolygon(QPolygonF() << end << mid1 << back << mid2);
            break;
        }
        default: {
            // Simple filled arrowhead
            painter->setBrush(QBrush(pen.color()));
            painter->drawPolygon(QPolygonF() << end << p1 << p2);
            break;
        }
    }
}
