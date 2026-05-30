#pragma once

#include <QString>
#include <QJsonObject>
#include <memory>

class Edge {
public:
    enum class Type {
        Generic,
        Association,
        Dependency,
        Inheritance,
        Composition,
        Aggregation,
        Implementation,
        Flow,
        Message,
        Contains
    };

    explicit Edge(const QString& id = QString(),
                  const QString& sourceId = QString(),
                  const QString& targetId = QString(),
                  Type type = Type::Generic,
                  const QString& label = QString());

    // Identity
    QString id() const { return m_id; }
    Type type() const { return m_type; }
    void setType(Type type) { m_type = type; }

    // Connections
    QString sourceId() const { return m_sourceId; }
    void setSourceId(const QString& id) { m_sourceId = id; }
    QString targetId() const { return m_targetId; }
    void setTargetId(const QString& id) { m_targetId = id; }

    // Label
    QString label() const { return m_label; }
    void setLabel(const QString& label) { m_label = label; }

    // Serialization
    QJsonObject toJson() const;
    static std::shared_ptr<Edge> fromJson(const QJsonObject& json);

    // Utility
    static QString typeToString(Type type);
    static Type stringToType(const QString& str);

private:
    QString m_id;
    QString m_sourceId;
    QString m_targetId;
    Type m_type = Type::Generic;
    QString m_label;
};
