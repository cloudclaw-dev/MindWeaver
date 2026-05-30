#include "InputBar.h"

#include <spdlog/spdlog.h>

InputBar::InputBar(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    connectSignals();
}

void InputBar::setupUI()
{
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 6, 12, 6);

    m_lineEdit = new HistoryLineEdit(this);
    m_lineEdit->setPlaceholderText(
        "Type a command... (e.g. 'Create a user login class diagram')");
    m_lineEdit->setMinimumHeight(36);
    m_lineEdit->setStyleSheet(
        "QLineEdit {"
        "   border: 1px solid #ccc;"
        "   border-radius: 6px;"
        "   padding: 4px 12px;"
        "   font-size: 14px;"
        "}"
        "QLineEdit:focus {"
        "   border: 2px solid #4a90d9;"
        "}"
    );
    layout->addWidget(m_lineEdit, 1);

    m_sendButton = new QPushButton("Send", this);
    m_sendButton->setMinimumSize(80, 36);
    m_sendButton->setStyleSheet(
        "QPushButton {"
        "   background-color: #4a90d9;"
        "   color: white;"
        "   border: none;"
        "   border-radius: 6px;"
        "   font-size: 14px;"
        "   font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "   background-color: #357abd;"
        "}"
        "QPushButton:pressed {"
        "   background-color: #2a5f9e;"
        "}"
    );
    layout->addWidget(m_sendButton);
}

void InputBar::connectSignals()
{
    connect(m_sendButton, &QPushButton::clicked,
            this, &InputBar::onSubmit);

    connect(m_lineEdit, &QLineEdit::returnPressed,
            this, &InputBar::onSubmit);

    // History navigation via custom signals from HistoryLineEdit
    auto* historyEdit = qobject_cast<HistoryLineEdit*>(m_lineEdit);
    if (historyEdit) {
        connect(historyEdit, &HistoryLineEdit::historyUp,
                this, &InputBar::onHistoryUp);
        connect(historyEdit, &HistoryLineEdit::historyDown,
                this, &InputBar::onHistoryDown);
    }
}

void InputBar::onSubmit()
{
    QString text = m_lineEdit->text().trimmed();
    if (text.isEmpty())
        return;

    // Add to history
    m_history.append(text);
    m_historyIndex = m_history.size();

    m_lineEdit->clear();
    emit inputSubmitted(text);

    spdlog::debug("Input submitted: {}", text.toUtf8().toStdString());
}

void InputBar::onHistoryUp()
{
    if (m_history.isEmpty())
        return;

    if (m_historyIndex == m_history.size())
        m_draftText = m_lineEdit->text();

    if (m_historyIndex > 0) {
        m_historyIndex--;
        m_lineEdit->setText(m_history[m_historyIndex]);
    }
}

void InputBar::onHistoryDown()
{
    if (m_history.isEmpty())
        return;

    if (m_historyIndex < m_history.size() - 1) {
        m_historyIndex++;
        m_lineEdit->setText(m_history[m_historyIndex]);
    } else {
        m_historyIndex = m_history.size();
        m_lineEdit->setText(m_draftText);
    }
}

void InputBar::setInputText(const QString& text)
{
    m_lineEdit->setText(text);
}

QString InputBar::inputText() const
{
    return m_lineEdit->text();
}

void InputBar::setPlaceholder(const QString& text)
{
    m_lineEdit->setPlaceholderText(text);
}
