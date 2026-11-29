#ifndef SCOPE_EXIT_HPP
#define SCOPE_EXIT_HPP
#include <utility>

template <typename F>
class ScopeExit {
public:
    explicit ScopeExit(F f) : f_(std::move(f)) {}
    ~ScopeExit() {
        // TODO: call f_ unless dismissed
    }
    ScopeExit(ScopeExit&& other) : f_(std::move(other.f_)) {
        // TODO
    }
    ScopeExit(const ScopeExit&) = delete;
    ScopeExit& operator=(const ScopeExit&) = delete;
    ScopeExit& operator=(ScopeExit&&) = delete;

    void dismiss() noexcept {
        // TODO
    }

private:
    F f_;
};

template <typename F>
ScopeExit<F> make_scope_exit(F f) {
    return ScopeExit<F>(std::move(f));
}

#endif
