#include "api.h"
#include "emb_test.h"

static volatile uint32_t s_latch;
#define JUNK 0xA5A5F00Fu

/* Reads of a write-only register return garbage: simulate by poisoning it. */
static void poison(void) { s_latch = JUNK; }

TEST(init_writes_register) {
    wo_port_t p;
    poison();
    wo_port_init(&p, &s_latch, 0x0000000Fu);
    CHECK_EQ(s_latch, 0x0000000Fu);
    CHECK_EQ(wo_port_get(&p), 0x0000000Fu);
}

TEST(set_clear_toggle_never_read_register) {
    wo_port_t p;
    wo_port_init(&p, &s_latch, 0);
    poison();
    wo_port_set(&p, 0x11u);
    CHECK_EQ(s_latch, 0x11u);
    poison();
    wo_port_set(&p, 0x100u);
    CHECK_EQ(s_latch, 0x111u);
    poison();
    wo_port_clear(&p, 0x10u);
    CHECK_EQ(s_latch, 0x101u);
    poison();
    wo_port_toggle(&p, 0x3u);
    CHECK_EQ(s_latch, 0x102u);
    CHECK_EQ(wo_port_get(&p), 0x102u);
}

TEST(write_field_keeps_other_bits) {
    wo_port_t p;
    wo_port_init(&p, &s_latch, 0xFFFF0000u);
    poison();
    wo_port_write_field(&p, 0x0000FF00u, 0x12345678u); /* only 0x56 lands */
    CHECK_EQ(s_latch, 0xFFFF5600u);
    poison();
    wo_port_write_field(&p, 0xF0000000u, 0u);
    CHECK_EQ(s_latch, 0x0FFF5600u);
}

TEST(get_uses_shadow_not_register) {
    wo_port_t p;
    wo_port_init(&p, &s_latch, 0x5u);
    poison();
    CHECK_EQ(wo_port_get(&p), 0x5u);
}
