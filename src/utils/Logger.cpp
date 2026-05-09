#include "Logger.h"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <sstream>

Logger& Logger::instance() {
    static Logger inst;
    return inst;
}

void Logger::setLevel(Level level) {
    std::lock_guard<std::mutex> lock(mutex_);
    minLevel_ = level;
}

void Logger::setFile(const std::string& path) {
    std::lock_guard<std::mutex> lock(mutex_);
    file_.open(path, std::ios::app);
}

void Logger::debug(const std::string& msg)   { log(Level::Debug,   msg); }
void Logger::info(const std::string& msg)    { log(Level::Info,    msg); }
void Logger::warning(const std::string& msg) { log(Level::Warning, msg); }
void Logger::error(const std::string& msg)   { log(Level::Error,   msg); }

void Logger::log(Level level, const std::string& msg) {
    if (level < minLevel_) return;

    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif

    const char* labels[] = {"DEBUG", "INFO", "WARN", "ERROR"};
    std::ostringstream line;
    line << "[" << std::put_time(&tm, "%H:%M:%S") << "] "
         << "[" << labels[static_cast<int>(level)] << "] "
         << msg << "\n";

    std::lock_guard<std::mutex> lock(mutex_);
    std::cerr << line.str();
    if (file_.is_open()) file_ << line.str();
}
