#include "AISettingsWidget.h"

#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTimer>

#include <spdlog/spdlog.h>

AISettingsWidget::AISettingsWidget(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("AI Settings");
    setMinimumSize(480, 400);
    setupUI();
    loadConfig();
}

void AISettingsWidget::setupUI()
{
    auto* mainLayout = new QVBoxLayout(this);

    // --- Preset selector ---
    auto* presetGroup = new QGroupBox("Preset Configuration", this);
    auto* presetLayout = new QHBoxLayout(presetGroup);
    m_presetCombo = new QComboBox(this);
    m_presetCombo->addItem("-- Select Preset --");
    presetLayout->addWidget(new QLabel("Preset:", this));
    presetLayout->addWidget(m_presetCombo, 1);
    mainLayout->addWidget(presetGroup);

    connect(m_presetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &AISettingsWidget::onPresetSelected);

    // --- Connection settings ---
    auto* connGroup = new QGroupBox("Connection", this);
    auto* formLayout = new QFormLayout(connGroup);

    m_baseUrlEdit = new QLineEdit(this);
    m_baseUrlEdit->setPlaceholderText("https://api.openai.com/v1");
    formLayout->addRow("API Base URL:", m_baseUrlEdit);

    m_apiKeyEdit = new QLineEdit(this);
    m_apiKeyEdit->setEchoMode(QLineEdit::Password);
    m_apiKeyEdit->setPlaceholderText("sk-...");
    formLayout->addRow("API Key:", m_apiKeyEdit);

    m_modelCombo = new QComboBox(this);
    m_modelCombo->setEditable(true);
    formLayout->addRow("Model:", m_modelCombo);

    mainLayout->addWidget(connGroup);

    // --- Advanced settings ---
    auto* advGroup = new QGroupBox("Advanced", this);
    auto* advLayout = new QFormLayout(advGroup);

    auto* tempLayout = new QHBoxLayout();
    m_temperatureSlider = new QSlider(Qt::Horizontal, this);
    m_temperatureSlider->setRange(0, 100);
    m_temperatureSlider->setValue(10);
    m_temperatureLabel = new QLabel("0.1", this);
    m_temperatureLabel->setMinimumWidth(35);
    tempLayout->addWidget(m_temperatureSlider, 1);
    tempLayout->addWidget(m_temperatureLabel);
    advLayout->addRow("Temperature:", tempLayout);

    connect(m_temperatureSlider, &QSlider::valueChanged, this, [this](int val) {
        double t = val / 100.0;
        m_temperatureLabel->setText(QString::number(t, 'f', 2));
    });

    m_maxTokensSpin = new QSpinBox(this);
    m_maxTokensSpin->setRange(256, 32768);
    m_maxTokensSpin->setSingleStep(256);
    m_maxTokensSpin->setValue(4096);
    advLayout->addRow("Max Tokens:", m_maxTokensSpin);

    m_timeoutSpin = new QSpinBox(this);
    m_timeoutSpin->setRange(5, 300);
    m_timeoutSpin->setValue(30);
    m_timeoutSpin->setSuffix(" sec");
    advLayout->addRow("Timeout:", m_timeoutSpin);

    m_headersEdit = new QTextEdit(this);
    m_headersEdit->setMaximumHeight(60);
    m_headersEdit->setPlaceholderText("{\"X-Custom-Header\": \"value\"}");
    m_headersEdit->setStyleSheet(
        "QTextEdit {"
        "   font-family: Consolas, 'Courier New', monospace;"
        "   font-size: 12px;"
        "}"
    );
    advLayout->addRow("Custom Headers:", m_headersEdit);

    mainLayout->addWidget(advGroup);

    // --- Buttons ---
    auto* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();

    m_testButton = new QPushButton("Test Connection", this);
    connect(m_testButton, &QPushButton::clicked, this, &AISettingsWidget::onTestConnection);
    btnLayout->addWidget(m_testButton);

    m_saveButton = new QPushButton("Save", this);
    m_saveButton->setDefault(true);
    connect(m_saveButton, &QPushButton::clicked, this, &AISettingsWidget::onSave);
    btnLayout->addWidget(m_saveButton);

    auto* cancelButton = new QPushButton("Cancel", this);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    btnLayout->addWidget(cancelButton);

    mainLayout->addLayout(btnLayout);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setWordWrap(true);
    mainLayout->addWidget(m_statusLabel);
}

void AISettingsWidget::loadConfig()
{
    auto& mgr = AIConfigManager::instance();
    AIConfig config = mgr.config();
    m_presets = mgr.presets();

    m_baseUrlEdit->setText(config.baseUrl);
    m_apiKeyEdit->setText(config.apiKey);

    // Populate presets combo
    for (const auto& preset : m_presets) {
        m_presetCombo->addItem(preset.name);
    }

    // Set model combo
    m_modelCombo->setCurrentText(config.model);
    m_temperatureSlider->setValue(static_cast<int>(config.temperature * 100));
    m_maxTokensSpin->setValue(config.maxTokens);
    m_timeoutSpin->setValue(config.timeout);
    m_headersEdit->setPlainText(config.customHeaders);
}

AIConfig AISettingsWidget::currentConfig() const
{
    AIConfig config;
    config.baseUrl = m_baseUrlEdit->text().trimmed();
    config.apiKey = m_apiKeyEdit->text().trimmed();
    config.model = m_modelCombo->currentText().trimmed();
    config.temperature = m_temperatureSlider->value() / 100.0;
    config.maxTokens = m_maxTokensSpin->value();
    config.timeout = m_timeoutSpin->value();
    config.customHeaders = m_headersEdit->toPlainText().trimmed();
    return config;
}

void AISettingsWidget::onSave()
{
    AIConfig config = currentConfig();

    if (config.baseUrl.isEmpty()) {
        m_statusLabel->setText("Base URL cannot be empty.");
        m_statusLabel->setStyleSheet("color: red;");
        return;
    }

    auto& mgr = AIConfigManager::instance();
    mgr.setConfig(config);
    mgr.save();

    spdlog::info("AI config saved: baseUrl={}, model={}",
                 config.baseUrl.toUtf8().toStdString(), config.model.toUtf8().toStdString());

    emit configChanged(config);
    accept();
}

void AISettingsWidget::onTestConnection()
{
    AIConfig config = currentConfig();
    if (config.baseUrl.isEmpty() || config.model.isEmpty()) {
        m_statusLabel->setText("Please fill in Base URL and Model.");
        m_statusLabel->setStyleSheet("color: red;");
        return;
    }

    m_testButton->setEnabled(false);
    m_statusLabel->setText("Testing connection...");
    m_statusLabel->setStyleSheet("color: gray;");

    auto* manager = new QNetworkAccessManager(this);
    QUrl url(config.baseUrl + "/chat/completions");
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!config.apiKey.isEmpty())
        request.setRawHeader("Authorization", ("Bearer " + config.apiKey).toUtf8());

    QJsonObject body;
    body["model"] = config.model;
    QJsonArray messages;
    QJsonObject msg;
    msg["role"] = "user";
    msg["content"] = "hi";
    messages.append(msg);
    body["messages"] = messages;
    body["max_tokens"] = 5;

    QNetworkReply* reply = manager->post(request, QJsonDocument(body).toJson());

    // Timeout
    QTimer::singleShot(config.timeout * 1000, reply, [this, reply]() {
        if (reply->isRunning()) {
            reply->abort();
        }
    });

    connect(reply, &QNetworkReply::finished, this, [this, reply, manager]() {
        m_testButton->setEnabled(true);
        reply->deleteLater();
        manager->deleteLater();

        if (reply->error() == QNetworkReply::OperationCanceledError) {
            m_statusLabel->setText("Connection timed out. Check network.");
            m_statusLabel->setStyleSheet("color: red;");
            return;
        }

        if (reply->error() != QNetworkReply::NoError) {
            int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            QString err;
            if (status == 401)
                err = "Authentication failed (401). Check your API key.";
            else if (status == 404)
                err = QString("Model not found (404). Check model name: %1").arg(reply->errorString());
            else
                err = QString("Connection failed: %1").arg(reply->errorString());
            m_statusLabel->setText(err);
            m_statusLabel->setStyleSheet("color: red;");
            spdlog::warn("Test connection failed: {}", err.toUtf8().toStdString());
            return;
        }

        m_statusLabel->setText("Connection successful. Model is available.");
        m_statusLabel->setStyleSheet("color: green;");
        spdlog::info("Test connection succeeded");
    });
}

void AISettingsWidget::onPresetSelected(int index)
{
    // index 0 is "-- Select Preset --"
    if (index <= 0 || index > m_presets.size())
        return;

    applyPreset(m_presets[index - 1]);
}

void AISettingsWidget::applyPreset(const PresetConfig& preset)
{
    m_baseUrlEdit->setText(preset.baseUrl);
    if (!preset.apiKey.isEmpty())
        m_apiKeyEdit->setText(preset.apiKey);

    m_modelCombo->clear();
    for (const auto& m : preset.models)
        m_modelCombo->addItem(m);
    if (!preset.models.isEmpty())
        m_modelCombo->setCurrentIndex(0);
}
