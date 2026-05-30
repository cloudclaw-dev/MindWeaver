#include "ChatHistory.h"

#include <QJsonObject>
#include <QMouseEvent>
#include <QScrollBar>

// --- MessageBubble ---

MessageBubble::MessageBubble(const ChatMessage& msg, QWidget* parent)
    : QWidget(parent)
    , m_msg(msg)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 6, 10, 6);
    layout->setSpacing(2);

    m_roleLabel = new QLabel(this);
    m_roleLabel->setStyleSheet("font-weight: bold; font-size: 11px;");

    m_contentLabel = new QLabel(this);
    m_contentLabel->setWordWrap(true);
    m_contentLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_contentLabel->setStyleSheet("font-size: 13px;");

    if (m_msg.role == ChatMessage::User) {
        m_roleLabel->setText("You");
        m_roleLabel->setStyleSheet("font-weight: bold; font-size: 11px; color: #4a90d9;");
        setStyleSheet(
            "MessageBubble {"
            "   background-color: #e8f0fe;"
            "   border: 1px solid #c4d8f0;"
            "   border-radius: 8px;"
            "   margin: 3px 40px 3px 8px;"
            "}"
        );
    } else {
        m_roleLabel->setText("AI");
        m_roleLabel->setStyleSheet("font-weight: bold; font-size: 11px; color: #2e7d32;");
        setStyleSheet(
            "MessageBubble {"
            "   background-color: #e8f5e9;"
            "   border: 1px solid #b8dab9;"
            "   border-radius: 8px;"
            "   margin: 3px 8px 3px 40px;"
            "}"
        );
    }

    m_contentLabel->setText(m_msg.content);
    layout->addWidget(m_roleLabel);
    layout->addWidget(m_contentLabel);
}

void MessageBubble::setContent(const QString& content)
{
    m_msg.content = content;
    m_contentLabel->setText(content);
}

// --- ChatHistory ---

ChatHistory::ChatHistory(QWidget* parent)
    : QWidget(parent)
{
    auto* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setStyleSheet(
        "QScrollArea { background-color: #fafafa; border: none; }"
        "QScrollBar:vertical { width: 8px; }"
        "QScrollBar::handle:vertical { background: #ccc; border-radius: 4px; min-height: 30px; }"
    );

    m_container = new QWidget(m_scrollArea);
    m_layout = new QVBoxLayout(m_container);
    m_layout->setAlignment(Qt::AlignTop);
    m_layout->setSpacing(0);
    m_layout->setContentsMargins(4, 4, 4, 4);
    m_layout->addStretch();

    m_scrollArea->setWidget(m_container);
    outerLayout->addWidget(m_scrollArea);
}

void ChatHistory::addUserMessage(const QString& text)
{
    addBubble(ChatMessage{ChatMessage::User, text});
}

void ChatHistory::addAssistantMessage(const QString& text)
{
    addBubble(ChatMessage{ChatMessage::Assistant, text});
}

void ChatHistory::updateLastAssistantMessage(const QString& text)
{
    // Find last assistant bubble and update it
    for (int i = m_bubbles.size() - 1; i >= 0; --i) {
        if (m_bubbles[i]->message().role == ChatMessage::Assistant) {
            m_bubbles[i]->setContent(text);
            scrollToBottom();
            return;
        }
    }
    // No assistant bubble found, create one
    addAssistantMessage(text);
}

void ChatHistory::clearHistory()
{
    for (auto* bubble : m_bubbles) {
        m_layout->removeWidget(bubble);
        delete bubble;
    }
    m_bubbles.clear();
}

void ChatHistory::addBubble(const ChatMessage& msg)
{
    auto* bubble = new MessageBubble(msg, m_container);
    // Insert before the stretch at the end
    m_layout->insertWidget(m_layout->count() - 1, bubble);
    m_bubbles.append(bubble);
    scrollToBottom();
}

void ChatHistory::scrollToBottom()
{
    QMetaObject::invokeMethod(m_scrollArea, [this]() {
        QScrollBar* bar = m_scrollArea->verticalScrollBar();
        bar->setValue(bar->maximum());
    }, Qt::QueuedConnection);
}

QJsonArray ChatHistory::toJsonArray() const
{
    QJsonArray arr;
    for (const auto* bubble : m_bubbles) {
        const ChatMessage& msg = bubble->message();
        QJsonObject obj;
        obj["role"] = (msg.role == ChatMessage::User) ? "user" : "assistant";
        obj["content"] = msg.content;
        arr.append(obj);
    }
    return arr;
}

void ChatHistory::loadFromJsonArray(const QJsonArray& arr)
{
    clearHistory();
    for (const auto& val : arr) {
        QJsonObject obj = val.toObject();
        QString role = obj["role"].toString();
        QString content = obj["content"].toString();
        if (role == "user")
            addBubble(ChatMessage{ChatMessage::User, content});
        else
            addBubble(ChatMessage{ChatMessage::Assistant, content});
    }
}
