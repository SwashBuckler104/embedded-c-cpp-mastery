/*
 * Exercise 02 - warm-up (20 min) - A scope guard for cleanup without exceptions
 *
 * Initialisation sequences in firmware have many steps, and each failure must undo the steps
 * before it. Without exceptions, the usual C answer is a ladder of goto cleanup_n labels. In
 * C++, a scope guard runs a callable when the scope ends, unless the code reaches the point
 * where the work should be kept and dismisses it:
 *
 *     bool radio_start() {
 *         if (!power_on()) return false;
 *         auto off = make_scope_exit([] { power_off(); });
 *         if (!load_firmware()) return false;      // power_off() runs
 *         off.dismiss();                            // success: keep the power on
 *         return true;
 *     }
 *
 * Implement below:
 *
 *     template <typename F> class ScopeExit {
 *     public:
 *         explicit ScopeExit(F f);
 *         ~ScopeExit();                    // calls f once, unless dismissed
 *         ScopeExit(ScopeExit&& other);    // takes over the duty; other no longer calls anything
 *         ScopeExit(const ScopeExit&) = delete;
 *         ScopeExit& operator=(const ScopeExit&) = delete;
 *         ScopeExit& operator=(ScopeExit&&) = delete;
 *         void dismiss() noexcept;
 *     };
 *
 *     template <typename F> ScopeExit<F> make_scope_exit(F f);
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined exercise.cpp -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.cpp.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <cstdint>
#include <cstdio>
#include <utility>

/* ===================== YOUR CODE ===================== */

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

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Two members: the callable and a bool active_. The destructor calls the callable if active_.
 *
 * 2. The move constructor must set other.active_ = false, or both objects run the cleanup: the
 *    same class of bug as a double free.
 */
