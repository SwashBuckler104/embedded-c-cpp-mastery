#include <atomic>

#include "api.hpp"

namespace {
std::atomic<int> g_constructions{0};
}

Logger::Logger() { ++g_constructions; }

int Logger::constructions() { return g_constructions.load(); }

Logger& Logger::instance() {
    // TODO: a new object on every call (and a leak). Return one shared instance.
    static thread_local Logger* p = nullptr;
    p = new Logger();
    return *p;
}

void Logger::log(int value) {
    ring_[static_cast<unsigned>(count_) % ring_.size()] = value; // TODO: not thread-safe
    ++count_;
}

int Logger::count() const { return count_; }
