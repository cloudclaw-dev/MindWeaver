#include "Node.h"

Node::Node(const QString& id, Type type, const QString& label)
    : m_id(id.isEmpty() ? QUuid::createUuid().toString(QUuid::WithoutBraces) : id)
    , m_type(type)
    , m_label(label)
{
}

void Node::setProperty(const QString& key, const QString& value)
{
    m_properties[key] = value;
}

QString Node::property(const QString& key) const
{
    return m_properties.value(key);
}

QStringList Node::attributes() const
{
    return m_properties.value("attributes").split("\n", Qt::SkipEmptyParts);
}

void Node::setAttributes(const QStringList& attrs)
{
    m_properties["attributes"] = attrs.join("\n");
}

QStringList Node::methods() const
{
    return m_properties.value("methods").split("\n", Qt::SkipEmptyParts);
}

void Node::setMethods(const QStringList& methods)
{
    m_properties["methods"] = methods.join("\n");
}

QString Node::stereotype() const
{
    return m_properties.value("stereotype");
}

void Node::setStereotype(const QString& stereo)
{
    m_properties["stereotype"] = stereo;
}

QJsonObject Node::toJson() const
{
    QJsonObject obj;
    obj["id"] = m_id;
    obj["type"] = typeToString(m_type);
    obj["label"] = m_label;
    obj["x"] = m_position.x();
    obj["y"] = m_position.y();
    obj["width"] = m_width;
    obj["height"] = m_height;

    QJsonObject props;
    for (auto it = m_properties.constBegin(); it != m_properties.constEnd(); ++it) {
        props[it.key()] = it.value();
    }
    if (!props.isEmpty())
        obj["data"] = props;

    return obj;
}

std::shared_ptr<Node> Node::fromJson(const QJsonObject& json)
{
    auto node = std::make_shared<Node>(
        json["id"].toString(),
        stringToType(json["type"].toString("generic")),
        json["label"].toString());

    node->setPosition(QPointF(json["x"].toDouble(), json["y"].toDouble()));
    node->setWidth(json["width"].toDouble(160.0));
    node->setHeight(json["height"].toDouble(80.0));

    if (json.contains("data") && json["data"].isObject()) {
        QJsonObject data = json["data"].toObject();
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

    return node;
}

QString Node::typeToString(Type type)
{
    switch (type) {
        case Type::Generic:    return "generic";
        case Type::Class:      return "class";
        case Type::Interface:  return "interface";
        case Type::Enum:       return "enum";
        case Type::Note:       return "note";
        case Type::Process:    return "process";
        case Type::Decision:   return "decision";
        case Type::DataStore:  return "datastore";
        case Type::Entity:     return "entity";
    }
    return "generic";
}

Node::Type Node::stringToType(const QString& str)
{
    if (str == "class")      return Type::Class;
    if (str == "interface")  return Type::Interface;
    if (str == "enum")       return Type::Enum;
    if (str == "note")       return Type::Note;
    if (str == "process")    return Type::Process;
    if (str == "decision")   return Type::Decision;
    if (str == "datastore")  return Type::DataStore;
    if (str == "entity")     return Type::Entity;
    return Type::Generic;
}
