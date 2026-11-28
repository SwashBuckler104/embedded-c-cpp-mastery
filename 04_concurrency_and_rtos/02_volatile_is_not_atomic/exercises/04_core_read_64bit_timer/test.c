#include "api.h"
#include "emb_test.h"

/* Fake hardware: the counter advances by `s_step` before every register read. */
static uint64_t s_counter;
static uint64_t s_step;

static uint32_t read_hi(void) {
    s_counter += s_step;
    return (uint32_t)(s_counter >> 32);
}
static uint32_t read_lo(void) {
    s_counter += s_step;
    return (uint32_t)(s_counter & 0xFFFFFFFFu);
}

static void check_window(uint64_t start, uint64_t step) {
    s_counter = start;
    s_step = step;
    const uint64_t before = s_counter;
    const uint64_t got = timer_read64(read_hi, read_lo);
    const uint64_t after = s_counter;
    CHECK(got >= before && got <= after); /* a value the counter really held during the call */
}

TEST(reads_across_the_low_word_wrap) {
    for (uint64_t off = 0; off < 8; off++) {
        check_window(0x00000001FFFFFFFDull + off, 1);
        check_window(0x00000001FFFFFFF0ull + off, 5);
    }
}

TEST(steady_values_far_from_wrap) {
    check_window(0x0000000012345678ull, 1);
    check_window(0xFFFFFFFF00000000ull, 1);
}
