#pragma once

#include <cstdio>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string_view>

enum class LogType
{
    Error,
    Log
};

class Logger
{
public:
    static Logger& Get();

    template<typename T>
    void Print(LogType type, const T& message)
    {
        std::ostringstream stream;
        stream << message;
        Write(type, stream.str());
    }

    template<typename... Args>
    void PrintFormat(LogType type, const char* format, Args... args)
    {
        char buffer[1024]{};
        if (std::snprintf(buffer, sizeof(buffer), format, args...) < 0)
            Write(LogType::Error, "[Logger] Invalid format string");
        else
            Write(type, buffer);
    }

private:
    Logger();
    void Write(LogType type, std::string_view message);

    std::mutex mutex_;
    std::ofstream file_;
};

#define LOG_DEBUG(x) Logger::Get().Print(LogType::Log, x)
#define LOG_ERROR(x) Logger::Get().Print(LogType::Error, x)
#define LOG_DEBUGF(...) Logger::Get().PrintFormat(LogType::Log, __VA_ARGS__)
#define LOG_ERRORF(...) Logger::Get().PrintFormat(LogType::Error, __VA_ARGS__)
