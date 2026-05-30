#pragma once

#include <QString>

// Simple rule-based intent classification (no AI call needed)
class IntentClassifier {
public:
    enum class Intent {
        Create,
        Update,
        Delete,
        Layout,
        Export,
        Unknown
    };

    static Intent classify(const QString& input);
    static QString intentToString(Intent intent);
};
