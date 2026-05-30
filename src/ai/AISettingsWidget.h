#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QSlider>
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QButtonGroup>
#include <QRadioButton>
#include <QTextEdit>

#include "AIConfig.h"

class AISettingsWidget : public QDialog {
    Q_OBJECT

public:
    explicit AISettingsWidget(QWidget* parent = nullptr);

    AIConfig currentConfig() const;

signals:
    void configChanged(const AIConfig& config);

private slots:
    void onSave();
    void onTestConnection();
    void onPresetSelected(int index);

private:
    void setupUI();
    void loadConfig();
    void applyPreset(const PresetConfig& preset);

    QLineEdit* m_baseUrlEdit = nullptr;
    QLineEdit* m_apiKeyEdit = nullptr;
    QComboBox* m_modelCombo = nullptr;
    QComboBox* m_presetCombo = nullptr;
    QSlider* m_temperatureSlider = nullptr;
    QLabel* m_temperatureLabel = nullptr;
    QSpinBox* m_maxTokensSpin = nullptr;
    QSpinBox* m_timeoutSpin = nullptr;
    QTextEdit* m_headersEdit = nullptr;
    QPushButton* m_testButton = nullptr;
    QPushButton* m_saveButton = nullptr;
    QLabel* m_statusLabel = nullptr;

    QVector<PresetConfig> m_presets;
};
