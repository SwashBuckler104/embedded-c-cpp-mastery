/*
 * Solution 03 - Publish a configuration by pointer (release/acquire)
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=thread solution.cpp -o solution && setarch -R ./solution
 *
 * The writer fills the unpublished buffer with plain stores, then publishes the pointer with
 * release. A reader loads the pointer with acquire, so every field written before the release
 * is visible to it.
 */

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <thread>

using namespace std;

struct Config {
    float kp, ki, kd;
    uint32_t version;
    uint32_t checksum;
};

/* ===================== SOLUTION ===================== */

static Config s_buf[2];
static atomic<const Config *> s_current{nullptr};

void config_init(const Config &initial) {
    s_buf[0] = initial;
    s_current.store(&s_buf[0], memory_order_release);
}

void config_publish(const Config &next) {
    // Only this writer changes s_current, so relaxed is enough to read it here.
    const Config *cur = s_current.load(memory_order_relaxed);
    Config *spare = (cur == &s_buf[0]) ? &s_buf[1] : &s_buf[0];
    *spare = next;                                  // plain stores into the unpublished buffer
    s_current.store(spare, memory_order_release);   // publish
}

const Config *config_current() { return s_current.load(memory_order_acquire); }

/* ============ CHECKS (same as exercise.cpp) ============ */

static int failures = 0;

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

static uint32_t sum_of(const Config &c) {
    return static_cast<uint32_t>(c.kp * 1000.0f) + static_cast<uint32_t>(c.ki * 1000.0f) +
           static_cast<uint32_t>(c.kd * 1000.0f) + c.version;
}

static Config make(uint32_t v) {
    const float f = static_cast<float>(v);
    Config c = {f * 0.001f, f * 0.002f, f * 0.003f, v, 0};
    c.checksum = sum_of(c);
    return c;
}

constexpr uint32_t VERSIONS = 3000;
static atomic<uint32_t> s_reader_seen{0}; // last version the reader finished with
static atomic<bool> s_stop{false};
static atomic<int> s_bad{0};

static void reader() {
    uint32_t last = 0;
    while (!s_stop.load()) {
        const Config *c = config_current();
        if (c->checksum != sum_of(*c) || c->version < last) {
            s_bad.store(1);
        }
        last = c->version;
        s_reader_seen.store(last); // hand-back: done with older buffers
    }
}

static void test_readers_never_see_partial_configs(void) {
    config_init(make(0));
    thread r(reader);
    for (uint32_t v = 1; v <= VERSIONS; v++) {
        // reuse the spare buffer only once the reader has moved on to version v-1
        while (s_reader_seen.load() + 1u < v) {
            this_thread::yield();
        }
        config_publish(make(v));
    }
    while (s_reader_seen.load() != VERSIONS) {
        this_thread::yield();
    }
    s_stop.store(true);
    r.join();
    check_eq(static_cast<uintmax_t>(s_bad.load()), 0, __LINE__);
    check_eq(config_current()->version, VERSIONS, __LINE__);
}

int main(void) {
    run("readers never see partial configs", test_readers_never_see_partial_configs);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
