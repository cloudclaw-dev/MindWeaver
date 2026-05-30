#pragma once

#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <QVector>

struct PresetConfig {
    QString name;
    QString baseUrl;
    QString apiKey;
    QStringList models;

    QJsonObject toJson() const;
    static PresetConfig fromJson(const QJsonObject& json);
};

struct AIConfig {
    QString baseUrl{"https://api.openai.com/v1"};
    QString apiKey;
    QString model{"gpt-4o"};
    double temperature{0.1};
    int maxTokens{4096};
    int timeout{30};
    QString customHeaders; // JSON format: {"X-Custom": "value", ...}

    QJsonObject toJson() const;
    static AIConfig fromJson(const QJsonObject& json);

    static QVector<PresetConfig> defaultPresets();
};

class AIConfigManager {
public:
    static AIConfigManager& instance();

    AIConfig config() const;
    void setConfig(const AIConfig& config);

    QVector<PresetConfig> presets() const;
    void setPresets(const QVector<PresetConfig>& presets);

    void load();
    void save() const;

private:
    AIConfigManager() = default;

    QString configFilePath() const;

    AIConfig m_config;
    QVector<PresetConfig> m_presets;
};
