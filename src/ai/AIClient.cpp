#include "AIClient.h"

#include <QJsonDocument>
#include <QUrl>
#include <spdlog/spdlog.h>

AIClient::AIClient(QObject* parent)
    : QObject(parent)
    , m_manager(new QNetworkAccessManager(this))
    , m_timeoutTimer(new QTimer(this))
{
    m_timeoutTimer->setSingleShot(true);
    connect(m_timeoutTimer, &QTimer::timeout, this, [this]() {
        if (m_currentReply) {
            m_currentReply->abort();
        }
    });
}

void AIClient::setConfig(const AIConfig& config)
{
    m_config = config;
}

void AIClient::chatAsync(const QJsonArray& messages)
{
    if (m_currentReply) {
        m_currentReply->abort();
        m_currentReply->deleteLater();
        m_currentReply = nullptr;
    }

    m_accumulatedContent.clear();

    QUrl url(m_config.baseUrl + "/chat/completions");

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!m_config.apiKey.isEmpty())
        request.setRawHeader("Authorization", ("Bearer " + m_config.apiKey).toUtf8());

    // Apply custom headers
    applyCustomHeaders(request);

    QJsonObject body;
    body["model"] = m_config.model;
    body["messages"] = messages;
    body["temperature"] = m_config.temperature;
    body["max_tokens"] = m_config.maxTokens;
    body["stream"] = true;

    QJsonDocument doc(body);
    spdlog::debug("AI request to {} model={}", m_config.baseUrl.toStdString(), m_config.model.toUtf8().toStdString());

    m_currentReply = m_manager->post(request, doc.toJson());

    connect(m_currentReply, &QIODevice::readyRead,
            this, &AIClient::onReadyRead);
    connect(m_currentReply, &QNetworkReply::finished,
            this, &AIClient::onFinished);

    // Start timeout
    m_timeoutTimer->start(m_config.timeout * 1000);
}

void AIClient::abort()
{
    if (m_currentReply) {
        m_timeoutTimer->stop();
        m_currentReply->abort();
    }
}

void AIClient::applyCustomHeaders(QNetworkRequest& request) const
{
    if (m_config.customHeaders.trimmed().isEmpty())
        return;

    QJsonParseError err;
    auto doc = QJsonDocument::fromJson(m_config.customHeaders.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        spdlog::warn("Invalid custom headers JSON: {}", err.errorString().toStdString());
        return;
    }

    auto obj = doc.object();
    for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
        QString value = it.value().toString();
        if (!value.isEmpty()) {
            request.setRawHeader(it.key().toUtf8(), value.toUtf8());
            spdlog::debug("Custom header: {} = {}", it.key().toStdString(), value.toStdString());
        }
    }
}

void AIClient::onReadyRead()
{
    if (!m_currentReply) return;

    while (m_currentReply->canReadLine()) {
        QByteArray line = m_currentReply->readLine().trimmed();

        if (line.isEmpty()) continue;
        if (!line.startsWith("data: ")) continue;

        QByteArray data = line.mid(6); // skip "data: "

        if (data == "[DONE]") {
            // Stream finished
            m_timeoutTimer->stop();
            return;
        }

        QJsonParseError err;
        auto doc = QJsonDocument::fromJson(data, &err);
        if (err.error != QJsonParseError::NoError) {
            spdlog::warn("SSE parse error: {}", err.errorString().toUtf8().toStdString());
            continue;
        }

        auto choices = doc.object().value("choices").toArray();
        if (choices.isEmpty()) continue;

        auto delta = choices[0].toObject().value("delta").toObject();
        QString content = delta.value("content").toString();

        if (!content.isEmpty()) {
            m_accumulatedContent += content;
            emit chunkReceived(content);
        }
    }
}

void AIClient::onFinished()
{
    m_timeoutTimer->stop();

    if (!m_currentReply) return;

    QNetworkReply::NetworkError error = m_currentReply->error();

    if (error == QNetworkReply::OperationCanceledError) {
        // Timeout
        emit errorOccurred("Request timed out");
        spdlog::warn("AI request timed out");
    } else if (error != QNetworkReply::NoError) {
        int status = m_currentReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QString body = m_currentReply->readAll();
        QString errMsg = QString("HTTP %1: %2").arg(status).arg(m_currentReply->errorString());
        emit errorOccurred(errMsg);
        spdlog::error("AI request failed: {} body={}", errMsg.toStdString(), body.left(200).toUtf8().toStdString());
    } else {
        emit completed(m_accumulatedContent);
        spdlog::info("AI response complete, {} chars", m_accumulatedContent.size());
    }

    m_currentReply->deleteLater();
    m_currentReply = nullptr;
}

void AIClient::testConnection()
{
    QJsonArray messages;
    QJsonObject msg;
    msg["role"] = "user";
    msg["content"] = "hi";
    messages.append(msg);

    // Temporarily disable streaming for test
    AIConfig testConfig = m_config;
    bool wasStream = false;
    Q_UNUSED(wasStream)

    QUrl url(testConfig.baseUrl + "/chat/completions");
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!testConfig.apiKey.isEmpty())
        request.setRawHeader("Authorization", ("Bearer " + testConfig.apiKey).toUtf8());

    // Apply custom headers for test too
    applyCustomHeaders(request);

    QJsonObject body;
    body["model"] = testConfig.model;
    body["messages"] = messages;
    body["max_tokens"] = 5;

    QJsonDocument doc(body);
    auto* reply = m_manager->post(request, doc.toJson());

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred(QString("Connection test failed: %1").arg(reply->errorString()));
        } else {
            emit completed("Connection test succeeded");
        }
        reply->deleteLater();
    });
}
