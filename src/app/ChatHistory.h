#pragma once

#include <QWidget>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QLabel>
#include <QList>
#include <QJsonArray>

struct ChatMessage {
    enum Role { User, Assistant };
    Role role;
    QString content;
};

class MessageBubble : public QWidget {
    Q_OBJECT
public:
    explicit MessageBubble(const ChatMessage& msg, QWidget* parent = nullptr);

    void setContent(const QString& content);
    ChatMessage message() const { return m_msg; }

private:
    ChatMessage m_msg;
    QLabel* m_contentLabel = nullptr;
    QLabel* m_roleLabel = nullptr;
};

class ChatHistory : public QWidget {
    Q_OBJECT

public:
    explicit ChatHistory(QWidget* parent = nullptr);

    void addUserMessage(const QString& text);
    void addAssistantMessage(const QString& text);
    void updateLastAssistantMessage(const QString& text);
    void clearHistory();

    // Serialize/deserialize chat messages for session persistence
    QJsonArray toJsonArray() const;
    void loadFromJsonArray(const QJsonArray& arr);

signals:
    void messageClicked(const ChatMessage& msg);

private:
    void addBubble(const ChatMessage& msg);
    void scrollToBottom();

    QScrollArea* m_scrollArea = nullptr;
    QWidget* m_container = nullptr;
    QVBoxLayout* m_layout = nullptr;
    QList<MessageBubble*> m_bubbles;
};
