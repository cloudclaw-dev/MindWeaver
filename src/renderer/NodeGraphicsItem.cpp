#include "NodeGraphicsItem.h"

#include "model/Node.h"

#include <QPainter>
#include <QBrush>
#include <QPen>
#include <QFont>
#include <QGraphicsSceneMouseEvent>
#include <spdlog/spdlog.h>

NodeGraphicsItem::NodeGraphicsItem(std::shared_ptr<Node> node, QGraphicsItem* parent)
    : QGraphicsRectItem(parent)
    , m_node(node)
{
    setFlag(QGraphicsItem::ItemIsMovable, true);
    setFlag(QGraphicsItem::ItemIsSelectable, true);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges, true);
    setAcceptHoverEvents(true);

    m_labelItem = new QGraphicsTextItem(this);
    m_labelItem->setDefaultTextColor(QColor(30, 30, 30));

    updateFromData();
    setupAppearance();
}

void NodeGraphicsItem::updateFromData()
{
    if (!m_node)
        return;

    setPos(m_node->position());

    // Update label
    QString labelText = m_node->label();
    QString stereo = m_node->stereotype();
    if (!stereo.isEmpty())
        labelText = stereo + "\n" + labelText;

    m_labelItem->setPlainText(labelText);

    // Set label font
    QFont font("Segoe UI", 11);
    if (m_node->type() == Node::Type::Class ||
        m_node->type() == Node::Type::Interface) {
        font.setBold(true);
        font.setPointSize(12);
    }
    m_labelItem->setFont(font);

    bool isClassLike = (m_node->type() == Node::Type::Class ||
                        m_node->type() == Node::Type::Interface ||
                        m_node->type() == Node::Type::Enum);

    if (isClassLike) {
        // Calculate proper size for 3-compartment UML box
        QStringList attrs = m_node->attributes();
        QStringList methods = m_node->methods();

        // Measure widest text for width calculation
        QFontMetricsF labelFm(font);
        double maxTextW = labelFm.horizontalAdvance(labelText) + 24; // padding

        QFont attrFont("Consolas", 9);
        QFontMetricsF attrFm(attrFont);
        for (const auto& attr : attrs)
            maxTextW = qMax(maxTextW, attrFm.horizontalAdvance(attr) + 24);
        for (const auto& method : methods)
            maxTextW = qMax(maxTextW, attrFm.horizontalAdvance(method) + 24);

        // Ensure minimum width for UML box appearance
        double w = qMax(qMax(m_node->width(), maxTextW), 140.0);

        // Calculate height: name compartment + attrs compartment + methods compartment
        // Each compartment has a minimum height so all 3 sections are always visible
        double labelH = m_labelItem->boundingRect().height() + 8; // name section
        double attrH = qMax(attrs.isEmpty() ? 20.0 : attrs.size() * 16.0 + 10, 20.0);
        double methodH = qMax(methods.isEmpty() ? 20.0 : methods.size() * 16.0 + 10, 20.0);
        double h = qMax(m_node->height(), labelH + attrH + methodH);

        setRect(0, 0, w, h);

        qreal textWidth = m_labelItem->boundingRect().width();
        qreal x = (w - textWidth) / 2.0;
        m_labelItem->setPos(x, 4);

        // Update node's stored size so edges recalculate correctly
        m_node->setWidth(w);
        m_node->setHeight(h);
    } else {
        double w = m_node->width();
        double h = m_node->height();
        setRect(0, 0, w, h);

        qreal textWidth = m_labelItem->boundingRect().width();
        qreal textHeight = m_labelItem->boundingRect().height();
        qreal x = (w - textWidth) / 2.0;
        m_labelItem->setPos(x, (h - textHeight) / 2.0);
    }

    setupAppearance();
}

void NodeGraphicsItem::setupAppearance()
{
    // Color scheme based on node type
    QColor fillColor;
    QColor borderColor;

    switch (m_node->type()) {
        case Node::Type::Class:
            fillColor = QColor(230, 240, 255);
            borderColor = QColor(70, 130, 200);
            break;
        case Node::Type::Interface:
            fillColor = QColor(230, 255, 230);
            borderColor = QColor(70, 170, 70);
            break;
        case Node::Type::Enum:
            fillColor = QColor(255, 245, 220);
            borderColor = QColor(200, 160, 50);
            break;
        case Node::Type::Decision:
            fillColor = QColor(255, 230, 230);
            borderColor = QColor(200, 70, 70);
            break;
        case Node::Type::Process:
            fillColor = QColor(240, 230, 255);
            borderColor = QColor(130, 70, 200);
            break;
        case Node::Type::Entity:
            fillColor = QColor(220, 255, 245);
            borderColor = QColor(50, 160, 120);
            break;
        default:
            fillColor = QColor(245, 245, 250);
            borderColor = QColor(150, 150, 170);
            break;
    }

    setBrush(QBrush(fillColor));
    QPen borderPen(borderColor, 1.5);
    setPen(borderPen);
}

QRectF NodeGraphicsItem::nodeRect() const
{
    return rect();
}

void NodeGraphicsItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
    Q_UNUSED(option)
    Q_UNUSED(widget)

    painter->setRenderHint(QPainter::Antialiasing);

    QPen currentPen = QGraphicsRectItem::pen();
    QBrush currentBrush = QGraphicsRectItem::brush();

    if (isSelected()) {
        currentPen.setColor(QColor(50, 120, 220));
        currentPen.setWidth(2.5);
    }

    bool isClassLike = m_node && (m_node->type() == Node::Type::Class ||
                                  m_node->type() == Node::Type::Interface ||
                                  m_node->type() == Node::Type::Enum);

    if (!isClassLike) {
        // Simple rounded box for non-class nodes
        painter->setPen(currentPen);
        painter->setBrush(currentBrush);
        painter->drawRoundedRect(rect(), 6, 6);
        return;
    }

    // --- 3-compartment UML box ---
    QStringList attrs = m_node->attributes();
    QStringList methods = m_node->methods();

    // Compartment boundaries
    qreal labelBottom = m_labelItem->pos().y() + m_labelItem->boundingRect().height() + 4;
    double attrH = attrs.isEmpty() ? 8 : attrs.size() * 16.0 + 10;
    qreal methodsTop = labelBottom + attrH;

    QColor separatorColor = currentPen.color();

    // 1) Draw background as three distinct rectangles (flat top, flat bottom, rounded corners)
    //    Top compartment: rounded top-left and top-right corners
    QPainterPath path;
    qreal r = 6.0; // corner radius
    QRectF rct = rect();
    path.moveTo(rct.left(), rct.top() + r);
    path.arcTo(QRectF(rct.left(), rct.top(), 2*r, 2*r), 180, -90);
    path.lineTo(rct.right() - r, rct.top());
    path.arcTo(QRectF(rct.right() - 2*r, rct.top(), 2*r, 2*r), 90, -90);
    path.lineTo(rct.right(), labelBottom);
    path.lineTo(rct.left(), labelBottom);
    path.closeSubpath();

    painter->setPen(Qt::NoPen);
    painter->setBrush(currentBrush);
    painter->drawPath(path);

    //    Middle compartment (attributes)
    QRectF attrRect(rct.left(), labelBottom, rct.width(), attrH);
    painter->drawRect(attrRect);

    //    Bottom compartment (methods): rounded bottom corners
    QPainterPath bottomPath;
    bottomPath.moveTo(rct.left(), methodsTop);
    bottomPath.lineTo(rct.right(), methodsTop);
    bottomPath.lineTo(rct.right(), rct.bottom() - r);
    bottomPath.arcTo(QRectF(rct.right() - 2*r, rct.bottom() - 2*r, 2*r, 2*r), 0, -90);
    bottomPath.lineTo(rct.left() + r, rct.bottom());
    bottomPath.arcTo(QRectF(rct.left(), rct.bottom() - 2*r, 2*r, 2*r), 270, -90);
    bottomPath.closeSubpath();
    painter->drawPath(bottomPath);

    // 2) Draw border
    painter->setPen(currentPen);
    painter->setBrush(Qt::NoBrush);
    painter->drawRoundedRect(rct, r, r);

    // 3) Draw separator lines
    painter->setPen(QPen(separatorColor, 1.0));
    painter->drawLine(QPointF(rct.left(), labelBottom), QPointF(rct.right(), labelBottom));
    painter->drawLine(QPointF(rct.left(), methodsTop), QPointF(rct.right(), methodsTop));

    // 4) Draw attributes text
    QFont attrFont("Consolas", 9);
    painter->setFont(attrFont);
    painter->setPen(QColor(60, 60, 60));
    qreal y = labelBottom + 14;
    const int maxVisible = 5;
    int count = 0;
    for (const auto& attr : attrs) {
        if (count >= maxVisible) {
            painter->drawText(QPointF(10, y), QStringLiteral("..."));
            break;
        }
        painter->drawText(QPointF(10, y), attr);
        y += 16;
        ++count;
    }

    // 5) Draw methods text
    y = methodsTop + 14;
    count = 0;
    for (const auto& method : methods) {
        if (count >= maxVisible) {
            painter->drawText(QPointF(10, y), QStringLiteral("..."));
            break;
        }
        painter->drawText(QPointF(10, y), method);
        y += 16;
        ++count;
    }
}

QVariant NodeGraphicsItem::itemChange(GraphicsItemChange change, const QVariant& value)
{
    if (change == ItemPositionHasChanged && m_node) {
        m_node->setPosition(pos());
    }
    return QGraphicsRectItem::itemChange(change, value);
}

void NodeGraphicsItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent* event)
{
    Q_UNUSED(event)
    spdlog::debug("Node double-clicked: {}", m_node->label().toUtf8().toStdString());
    QGraphicsRectItem::mouseDoubleClickEvent(event);
}
