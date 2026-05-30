#include "Logger.h"

#include <spdlog/spdlog.h>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

std::string Logger::toUtf8(const QString& msg)
{
    return msg.toUtf8().toStdString();
}

void Logger::init()
{
#ifdef Q_OS_WIN
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    spdlog::set_level(spdlog::level::debug);
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
    spdlog::info("Logger initialized");
}

void Logger::info(const QString& msg)
{
    spdlog::info(toUtf8(msg));
}

void Logger::warn(const QString& msg)
{
    spdlog::warn(toUtf8(msg));
}

void Logger::error(const QString& msg)
{
    spdlog::error(toUtf8(msg));
}

void Logger::debug(const QString& msg)
{
    spdlog::debug(toUtf8(msg));
}
