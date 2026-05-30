#include "AIConfig.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QStandardPaths>

#include <spdlog/spdlog.h>

// --- PresetConfig ---

QJsonObject PresetConfig::toJson() const
{
    QJsonObject obj;
    obj["name"] = name;
    obj["baseUrl"] = baseUrl;
    if (!apiKey.isEmpty())
        obj["apiKey"] = apiKey;
    QJsonArray modelsArr;
    for (const auto& m : models)
        modelsArr.append(m);
    obj["models"] = modelsArr;
    return obj;
}

PresetConfig PresetConfig::fromJson(const QJsonObject& json)
{
    PresetConfig p;
    p.name = json["name"].toString();
    p.baseUrl = json["baseUrl"].toString();
    p.apiKey = json["apiKey"].toString();
    QJsonArray arr = json["models"].toArray();
    for (const auto& v : arr)
        p.models.append(v.toString());
    return p;
}

// --- AIConfig ---

QJsonObject AIConfig::toJson() const
{
    QJsonObject obj;
    obj["baseUrl"] = baseUrl;
    obj["apiKey"] = apiKey;
    obj["model"] = model;
    obj["temperature"] = temperature;
    obj["maxTokens"] = maxTokens;
    obj["timeout"] = timeout;
    obj["customHeaders"] = customHeaders;
    return obj;
}

AIConfig AIConfig::fromJson(const QJsonObject& json)
{
    AIConfig c;
    c.baseUrl = json["baseUrl"].toString("https://api.openai.com/v1");
    c.apiKey = json["apiKey"].toString();
    c.model = json["model"].toString("gpt-4o");
    c.temperature = json["temperature"].toDouble(0.1);
    c.maxTokens = json["maxTokens"].toInt(4096);
    c.timeout = json["timeout"].toInt(30);
    c.customHeaders = json["customHeaders"].toString();
    return c;
}

QVector<PresetConfig> AIConfig::defaultPresets()
{
    return {
        {"OpenAI", "https://api.openai.com/v1", {}, {"gpt-4o", "gpt-4o-mini", "gpt-4-turbo"}},
        {"Ollama", "http://localhost:11434/v1", "ollama", {"qwen2.5:32b", "codellama:34b", "llama3.1:70b"}},
        {"DeepSeek", "https://api.deepseek.com/v1", {}, {"deepseek-chat", "deepseek-coder"}},
    };
}

// --- AIConfigManager ---

AIConfigManager& AIConfigManager::instance()
{
    static AIConfigManager mgr;
    return mgr;
}

AIConfig AIConfigManager::config() const
{
    return m_config;
}

void AIConfigManager::setConfig(const AIConfig& config)
{
    m_config = config;
}

QVector<PresetConfig> AIConfigManager::presets() const
{
    return m_presets;
}

void AIConfigManager::setPresets(const QVector<PresetConfig>& presets)
{
    m_presets = presets;
}

QString AIConfigManager::configFilePath() const
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/.mindweaver";
    QDir().mkpath(dir);
    return dir + "/config.json";
}

void AIConfigManager::load()
{
    QString path = configFilePath();
    QFile file(path);
    if (!file.exists()) {
        m_config = AIConfig{};
        m_presets = AIConfig::defaultPresets();
        spdlog::info("No config file found, using defaults");
        return;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        spdlog::warn("Cannot open config file: {}", path.toUtf8().toStdString());
        m_presets = AIConfig::defaultPresets();
        return;
    }

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isObject()) {
        spdlog::warn("Invalid config file format");
        m_presets = AIConfig::defaultPresets();
        return;
    }

    QJsonObject root = doc.object();
    m_config = AIConfig::fromJson(root["ai"].toObject());

    m_presets.clear();
    QJsonArray presetsArr = root["presets"].toArray();
    if (presetsArr.isEmpty()) {
        m_presets = AIConfig::defaultPresets();
    } else {
        for (const auto& v : presetsArr)
            m_presets.append(PresetConfig::fromJson(v.toObject()));
    }

    spdlog::info("Config loaded from {}", path.toUtf8().toStdString());
}

void AIConfigManager::save() const
{
    QString path = configFilePath();
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        spdlog::error("Cannot save config file: {}", path.toUtf8().toStdString());
        return;
    }

    QJsonObject root;
    root["ai"] = m_config.toJson();
    QJsonArray presetsArr;
    for (const auto& p : m_presets)
        presetsArr.append(p.toJson());
    root["presets"] = presetsArr;

    QJsonDocument doc(root);
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();

    spdlog::info("Config saved to {}", path.toUtf8().toStdString());
}
