#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>

#include "AIConfig.h"

class AIClient : public QObject {
    Q_OBJECT

public:
    explicit AIClient(QObject* parent = nullptr);

    void setConfig(const AIConfig& config);
    const AIConfig& config() const { return m_config; }

    // Streaming chat request
    void chatAsync(const QJsonArray& messages);

    // Non-streaming test connection
    void testConnection();

    // Abort in-flight request
    void abort();

signals:
    void chunkReceived(const QString& partialContent);
    void completed(const QString& fullContent);
    void errorOccurred(const QString& error);

private slots:
    void onReadyRead();
    void onFinished();

private:
    void applyCustomHeaders(QNetworkRequest& request) const;

private:
    QNetworkAccessManager* m_manager;
    AIConfig m_config;
    QNetworkReply* m_currentReply = nullptr;
    QString m_accumulatedContent;
    QTimer* m_timeoutTimer;
};
