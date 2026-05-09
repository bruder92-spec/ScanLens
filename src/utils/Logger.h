#pragma once
#include <string>
#include <fstream>
#include <mutex>

// Simple thread-safe logger writing to stderr and optionally a file.
class Logger {
public:
    enum class Level { Debug, Info, Warning, Error };

    static Logger& instance();

    void setLevel(Level level);
    void setFile(const std::string& path);

    void debug(const std::string& msg);
    void info(const std::string& msg);
    void warning(const std::string& msg);
    void error(const std::string& msg);

private:
    Logger() = default;
    void log(Level level, const std::string& msg);

    Level minLevel_ = Level::Info;
    std::ofstream file_;
    std::mutex mutex_;
};
