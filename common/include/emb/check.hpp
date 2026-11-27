#pragma once
// Tiny self-check helper used by every example.
// No exceptions, no heap, no iostream — just printf and an exit code,
// the same way you'd report a failed self-test on a microcontroller.

#include <cstdio>
#include <cstdlib>

namespace emb {

inline int& failure_count() {
    static int count = 0;
    return count;
}

inline void check(bool ok, const char* expr, const char* file, int line) {
    if (!ok) {
        std::printf("  [FAIL] %s  (%s:%d)\n", expr, file, line);
        ++failure_count();
    }
}

// Call at the end of main(): returns 0 when every check passed.
inline int report(const char* name) {
    if (failure_count() == 0) {
        std::printf("[PASS] %s\n", name);
        return EXIT_SUCCESS;
    }
    std::printf("[FAIL] %s: %d check(s) failed\n", name, failure_count());
    return EXIT_FAILURE;
}

}  // namespace emb

#define EMB_CHECK(cond) ::emb::check(static_cast<bool>(cond), #cond, __FILE__, __LINE__)
