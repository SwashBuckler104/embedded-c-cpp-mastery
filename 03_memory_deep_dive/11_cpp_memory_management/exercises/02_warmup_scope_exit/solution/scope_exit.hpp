#ifndef SCOPE_EXIT_HPP
#define SCOPE_EXIT_HPP
#include <utility>

template <typename F>
class ScopeExit {
public:
    explicit ScopeExit(F f) : f_(std::move(f)) {}
    ~ScopeExit() {
        if (active_) {
            f_();
        }
    }
    ScopeExit(ScopeExit&& other) : f_(std::move(other.f_)), active_(other.active_) {
        other.active_ = false; // exactly one object owns the duty
    }
    ScopeExit(const ScopeExit&) = delete;
    ScopeExit& operator=(const ScopeExit&) = delete;
    ScopeExit& operator=(ScopeExit&&) = delete;

    void dismiss() noexcept { active_ = false; }

private:
    F f_;
    bool active_ = true;
};

template <typename F>
ScopeExit<F> make_scope_exit(F f) {
    return ScopeExit<F>(std::move(f));
}

#endif
