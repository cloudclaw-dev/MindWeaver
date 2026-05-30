#include "IntentClassifier.h"

#include <QStringList>

IntentClassifier::Intent IntentClassifier::classify(const QString& input)
{
    QString lower = input.toLower().trimmed();

    // Export patterns
    QStringList exportPatterns = {
        "export", "save as png", "save as svg", "save as image",
        "save image", "export png", "export svg", "export image"
    };
    for (const auto& p : exportPatterns) {
        if (lower.contains(p)) return Intent::Export;
    }

    // Delete/remove patterns
    QStringList deletePatterns = {
        "delete", "remove", "get rid of", "erase", "clear all",
        "clear canvas", "drop the"
    };
    for (const auto& p : deletePatterns) {
        if (lower.contains(p)) return Intent::Delete;
    }

    // Layout patterns
    QStringList layoutPatterns = {
        "layout", "arrange", "rearrange", "organize", "align",
        "tidy up", "clean up", "reorder", "spread out", "auto layout"
    };
    for (const auto& p : layoutPatterns) {
        if (lower.contains(p)) return Intent::Layout;
    }

    // Update patterns
    QStringList updatePatterns = {
        "update", "modify", "change", "rename", "move",
        "add a", "add an", "connect", "link", "also add",
        "make it", "turn it into", "convert"
    };
    // Only match update if the canvas likely has content already
    for (const auto& p : updatePatterns) {
        if (lower.contains(p)) return Intent::Update;
    }

    // Create patterns - default for descriptive inputs
    QStringList createPatterns = {
        "create", "draw", "build", "generate", "make", "design",
        "show me", "i need", "i want", "help me", "sketch",
        "diagram", "chart", "flowchart", "class diagram"
    };
    for (const auto& p : createPatterns) {
        if (lower.contains(p)) return Intent::Create;
    }

    // Default: if the input is a description of something, treat as create
    // Short descriptive phrases usually mean "create this"
    if (lower.length() > 10) {
        return Intent::Create;
    }

    return Intent::Unknown;
}

QString IntentClassifier::intentToString(Intent intent)
{
    switch (intent) {
        case Intent::Create:  return "create";
        case Intent::Update:  return "update";
        case Intent::Delete:  return "delete";
        case Intent::Layout:  return "layout";
        case Intent::Export:  return "export";
        case Intent::Unknown: return "unknown";
    }
    return "unknown";
}
