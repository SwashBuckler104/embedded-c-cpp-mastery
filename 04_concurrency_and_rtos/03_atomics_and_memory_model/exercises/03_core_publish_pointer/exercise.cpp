/*
 * Exercise 03 - core (20 min) - Publish a configuration by pointer (release/acquire)
 *
 * A control loop reads its gains from a Config. A supervisor thread occasionally builds a new
 * configuration in a spare buffer and publishes it by swapping one atomic pointer. Readers
 * never block and never see a half-written configuration. This is the core of read-copy-update
 * (RCU) and of the double/triple buffering used between a planner and a controller.
 *
 *     struct Config { float kp, ki, kd; uint32_t version; uint32_t checksum; };
 *
 *     void config_init(const Config &initial);
 *     // Writer (one thread): copy next into the spare buffer, then publish it.
 *     void config_publish(const Config &next);
 *     // Reader (any thread): a pointer to the current, fully written configuration.
 *     const Config *config_current();
 *
 * RULES
 *   - Two static buffers and an atomic<const Config *>. No locks.
 *   - Publish with memory_order_release, read with memory_order_acquire.
 *   - One writer, and the writer may reuse a buffer only after the readers are done with it. The
 *     checks model that with a hand-back counter. Real systems use RCU grace periods or a third
 *     buffer.
 *
 * x86 hides this bug: its hardware keeps stores in order, so the checks pass even with a plain
 * pointer. ThreadSanitizer (-fsanitize=thread) sees it on any machine and reports a data race.
 * This exercise is in C++ because ThreadSanitizer does not work with C11 <threads.h> on GCC 11
 * and Clang 14. atomic<T *> works like C11 _Atomic(T *): load and store take the same
 * memory_order values.
 *
 * BUILD AND RUN
 *   g++ -std=c++20 -Wall -Wextra -g -fsanitize=thread exercise.cpp -o exercise && setarch -R ./exercise
 *
 *   (setarch -R turns off address randomisation for this run. Linux 6.x randomises more than
 *   ThreadSanitizer can handle.)
 *
 *   You are done when every line says PASS and ThreadSanitizer prints no WARNING.
 *   Then compare with solution.cpp. Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

static Config s_buf[2];
static const Config *s_current; // TODO: a plain pointer: racy publication

void config_init(const Config &initial) {
    s_buf[0] = initial;
    s_current = &s_buf[0];
}

void config_publish(const Config &next) {
    Config *spare = (s_current == &s_buf[0]) ? &s_buf[1] : &s_buf[0];
    *spare = next;
    s_current = spare;
}

const Config *config_current() { return s_current; }

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Writer: pick the buffer that is not current, fill it with plain stores, then
 *    s_current.store(buf, memory_order_release).
 *
 * 2. Reader: s_current.load(memory_order_acquire). Every field write that came before the
 *    release is now visible.
 *
 * 3. Why not memory_order_relaxed for the pointer? The reader could see the new pointer but stale
 *    field values. On ARM that really happens. ThreadSanitizer reports it as a race on the
 *    fields.
 *
 * FOLLOW-UP QUESTION
 *   - Write the same thing in C: _Atomic(const config_t *), atomic_store_explicit and
 *     atomic_load_explicit take the same memory orders.
 */
