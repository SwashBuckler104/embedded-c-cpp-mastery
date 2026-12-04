/*
 * Solution 02 - A scope guard for cleanup without exceptions
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined solution.cpp -o solution && ./solution
 */

#include <cstdint>
#include <cstdio>
#include <utility>

/* ===================== SOLUTION ===================== */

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

/* ============ CHECKS (same as exercise.cpp) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static int g_power_offs = 0;
static int g_steps_undone = 0;

static bool radio_start(bool firmware_ok) {
    auto off = make_scope_exit([] { ++g_power_offs; });
    if (!firmware_ok) {
        return false; // the guard powers off
    }
    off.dismiss();
    return true;
}

static void test_runs_on_failure_not_on_success(void) {
    g_power_offs = 0;
    check(!radio_start(false), __LINE__);
    check_eq((uintmax_t)g_power_offs, 1, __LINE__);
    check(radio_start(true), __LINE__);
    check_eq((uintmax_t)g_power_offs, 1, __LINE__);
}

static void test_several_guards_unwind_in_reverse_order(void) {
    int order[3] = {0, 0, 0};
    int n = 0;
    {
        auto a = make_scope_exit([&] { order[n++] = 1; });
        auto b = make_scope_exit([&] { order[n++] = 2; });
        auto c = make_scope_exit([&] { order[n++] = 3; });
    }
    check_eq((uintmax_t)n, 3, __LINE__);
    check_eq((uintmax_t)order[0], 3, __LINE__);
    check_eq((uintmax_t)order[1], 2, __LINE__);
    check_eq((uintmax_t)order[2], 1, __LINE__);
}

template <typename G>
static G pass_through(G g) {
    return g; // moves the guard out
}

static void test_moving_transfers_the_duty_once(void) {
    g_steps_undone = 0;
    {
        auto g = make_scope_exit([] { ++g_steps_undone; });
        auto h = std::move(g);
        auto k = pass_through(std::move(h));
        check_eq((uintmax_t)g_steps_undone, 0, __LINE__);
    }
    check_eq((uintmax_t)g_steps_undone, 1, __LINE__);
}

int main(void) {
    run("runs on failure not on success", test_runs_on_failure_not_on_success);
    run("several guards unwind in reverse order", test_several_guards_unwind_in_reverse_order);
    run("moving transfers the duty once", test_moving_transfers_the_duty_once);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
