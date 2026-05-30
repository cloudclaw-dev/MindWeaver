#pragma once

#include <QString>
#include <QStringList>
#include <QPointF>
#include <QJsonObject>
#include <QJsonArray>
#include <QUuid>
#include <QHash>
#include <memory>

class Node {
public:
    enum class Type {
        Generic,
        Class,
        Interface,
        Enum,
        Note,
        Process,
        Decision,
        DataStore,
        Entity
    };

    explicit Node(const QString& id = QString(),
                  Type type = Type::Generic,
                  const QString& label = QString());

    // Identity
    QString id() const { return m_id; }
    Type type() const { return m_type; }
    void setType(Type type) { m_type = type; }

    // Label
    QString label() const { return m_label; }
    void setLabel(const QString& label) { m_label = label; }

    // Position
    QPointF position() const { return m_position; }
    void setPosition(const QPointF& pos) { m_position = pos; }
    double x() const { return m_position.x(); }
    double y() const { return m_position.y(); }

    // Size
    double width() const { return m_width; }
    void setWidth(double w) { m_width = w; }
    double height() const { return m_height; }
    void setHeight(double h) { m_height = h; }

    // Generic properties (used by all diagram types)
    void setProperty(const QString& key, const QString& value);
    QString property(const QString& key) const;
    const QHash<QString, QString>& properties() const { return m_properties; }

    // Convenience: for class diagrams
    QStringList attributes() const;
    void setAttributes(const QStringList& attrs);
    QStringList methods() const;
    void setMethods(const QStringList& methods);
    QString stereotype() const;
    void setStereotype(const QString& stereo);

    // Serialization
    QJsonObject toJson() const;
    static std::shared_ptr<Node> fromJson(const QJsonObject& json);

    // Utility
    static QString typeToString(Type type);
    static Type stringToType(const QString& str);

private:
    QString m_id;
    Type m_type = Type::Generic;
    QString m_label;
    QPointF m_position;
    double m_width = 160.0;
    double m_height = 80.0;
    QHash<QString, QString> m_properties;
};
