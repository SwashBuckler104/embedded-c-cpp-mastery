#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

static int g_which;
static void h_default(void) { g_which = 1; }
static void h_uart(void) { g_which = 2; }
static void h_nmi(void) { g_which = 3; }

#define N 98u /* e.g. 16 system entries + 82 device IRQs */

static vector_t g_flash[N];
static _Alignas(4096) uint8_t g_ram[8192];

static void build_flash(void) {
    for (uint32_t i = 0; i < N; i++) {
        g_flash[i] = h_default;
    }
}

TEST(alignment_rule) {
    CHECK_EQ(vtor_alignment(1), 128);
    CHECK_EQ(vtor_alignment(128 / sizeof(vector_t)), 128);
    CHECK_EQ(vtor_alignment(128 / sizeof(vector_t) + 1), 256);
    uint32_t a = vtor_alignment(N);
    CHECK(a >= N * sizeof(vector_t));
    CHECK((a & (a - 1)) == 0);
    CHECK(a / 2 < N * sizeof(vector_t)); /* the smallest such power of two */
}

TEST(relocate_copies_to_an_aligned_address) {
    build_flash();
    /* Start the area at an awkward offset so the aligner has work to do. */
    vector_t *t = vector_table_relocate(g_flash, N, g_ram + 40, sizeof g_ram - 40);
    REQUIRE(t != NULL);
    uint32_t align = vtor_alignment(N);
    CHECK_EQ((uintptr_t)t % align, 0);
    CHECK((uint8_t *)t >= g_ram + 40);
    CHECK((uint8_t *)(t + N) <= g_ram + sizeof g_ram);
    CHECK(memcmp(t, g_flash, N * sizeof(vector_t)) == 0);
}

TEST(no_room_returns_null) {
    build_flash();
    CHECK(vector_table_relocate(g_flash, N, g_ram + 8, N * sizeof(vector_t)) == NULL);
    CHECK(vector_table_relocate(g_flash, N, g_ram, 16) == NULL);
}

TEST(install_handlers) {
    build_flash();
    vector_t *t = vector_table_relocate(g_flash, N, g_ram, sizeof g_ram);
    REQUIRE(t != NULL);
    CHECK(vector_table_set(t, N, 37, h_uart));
    t[16 + 37]();
    CHECK_EQ(g_which, 2);
    CHECK(vector_table_set(t, N, -14, h_nmi)); /* NMI */
    t[2]();
    CHECK_EQ(g_which, 3);
    CHECK(!vector_table_set(t, N, -15, h_uart)); /* Reset */
    CHECK(!vector_table_set(t, N, -16, h_uart));
    CHECK(!vector_table_set(t, N, (int32_t)N - 16, h_uart)); /* one past the end */
    CHECK(vector_table_set(t, N, (int32_t)N - 17, h_uart));  /* the last IRQ */
    CHECK(g_flash[16 + 37] == h_default);                    /* flash copy untouched */
}
