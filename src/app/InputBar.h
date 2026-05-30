#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QKeyEvent>

// Custom line edit that intercepts Up/Down arrows for history navigation
class HistoryLineEdit : public QLineEdit {
    Q_OBJECT
public:
    explicit HistoryLineEdit(QWidget* parent = nullptr) : QLineEdit(parent) {}

signals:
    void historyUp();
    void historyDown();

protected:
    void keyPressEvent(QKeyEvent* event) override
    {
        if (event->key() == Qt::Key_Up) {
            emit historyUp();
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_Down) {
            emit historyDown();
            event->accept();
            return;
        }
        QLineEdit::keyPressEvent(event);
    }
};

class InputBar : public QWidget {
    Q_OBJECT

public:
    explicit InputBar(QWidget* parent = nullptr);

    void setInputText(const QString& text);
    QString inputText() const;
    void setPlaceholder(const QString& text);

signals:
    void inputSubmitted(const QString& text);

private slots:
    void onSubmit();
    void onHistoryUp();
    void onHistoryDown();

private:
    void setupUI();
    void connectSignals();

    QLineEdit* m_lineEdit = nullptr;
    QPushButton* m_sendButton = nullptr;

    QStringList m_history;
    int m_historyIndex = -1;
    QString m_draftText;
};
