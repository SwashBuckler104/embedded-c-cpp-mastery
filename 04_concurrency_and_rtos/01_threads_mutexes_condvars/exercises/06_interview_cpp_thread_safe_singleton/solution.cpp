#include <atomic>

#include "api.hpp"

namespace {
std::atomic<int> g_constructions{0};
}

Logger::Logger() { ++g_constructions; }

int Logger::constructions() { return g_constructions.load(); }

Logger& Logger::instance() {
    // C++11 "magic static": initialised exactly once, thread-safely, on first call.
    static Logger s_instance;
    return s_instance;
}

void Logger::log(int value) {
    const std::lock_guard<std::mutex> lock(mutex_);
    ring_[static_cast<unsigned>(count_) % ring_.size()] = value;
    ++count_;
}

int Logger::count() const {
    const std::lock_guard<std::mutex> lock(mutex_);
    return count_;
}
