#pragma once

#include <QString>

class Logger {
public:
    static void init();
    static void info(const QString& msg);
    static void warn(const QString& msg);
    static void error(const QString& msg);
    static void debug(const QString& msg);

private:
    static std::string toUtf8(const QString& msg);
};
