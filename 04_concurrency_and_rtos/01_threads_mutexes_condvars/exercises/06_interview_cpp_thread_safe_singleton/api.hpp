#pragma once
#include <array>
#include <mutex>

class Logger {
public:
    static Logger& instance();
    void log(int value);
    int count() const;
    static int constructions();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

private:
    Logger();
    mutable std::mutex mutex_;
    std::array<int, 64> ring_{};
    int count_ = 0;
};
