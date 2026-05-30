#include "Edge.h"

#include <QUuid>

Edge::Edge(const QString& id, const QString& sourceId,
           const QString& targetId, Type type, const QString& label)
    : m_id(id.isEmpty() ? QUuid::createUuid().toString(QUuid::WithoutBraces) : id)
    , m_sourceId(sourceId)
    , m_targetId(targetId)
    , m_type(type)
    , m_label(label)
{
}

QJsonObject Edge::toJson() const
{
    QJsonObject obj;
    obj["id"] = m_id;
    obj["source"] = m_sourceId;
    obj["target"] = m_targetId;
    obj["type"] = typeToString(m_type);
    obj["label"] = m_label;
    return obj;
}

std::shared_ptr<Edge> Edge::fromJson(const QJsonObject& json)
{
    return std::make_shared<Edge>(
        json["id"].toString(),
        json["source"].toString(),
        json["target"].toString(),
        stringToType(json["type"].toString("generic")),
        json["label"].toString());
}

QString Edge::typeToString(Type type)
{
    switch (type) {
        case Type::Generic:        return "generic";
        case Type::Association:    return "association";
        case Type::Dependency:     return "dependency";
        case Type::Inheritance:    return "inheritance";
        case Type::Composition:    return "composition";
        case Type::Aggregation:    return "aggregation";
        case Type::Implementation: return "implementation";
        case Type::Flow:           return "flow";
        case Type::Message:        return "message";
        case Type::Contains:       return "contains";
    }
    return "generic";
}

Edge::Type Edge::stringToType(const QString& str)
{
    if (str == "association")    return Type::Association;
    if (str == "dependency")     return Type::Dependency;
    if (str == "inheritance")    return Type::Inheritance;
    if (str == "composition")    return Type::Composition;
    if (str == "aggregation")    return Type::Aggregation;
    if (str == "implementation") return Type::Implementation;
    if (str == "flow")           return Type::Flow;
    if (str == "message")        return Type::Message;
    if (str == "contains")       return Type::Contains;
    return Type::Generic;
}
