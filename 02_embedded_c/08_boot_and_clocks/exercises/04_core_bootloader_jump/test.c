#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

/* 512 KB of flash with a 32 KB bootloader, 128 KB of RAM, 98 vectors (392 bytes, so VTOR needs
 * 512-byte alignment). */
static const mem_map_t kMap = {0x08000000u, 0x08080000u, 0x20000000u, 0x20020000u};
#define APP_ADDR 0x08008000u
#define NVEC 98u

static char g_log[256];
static void rec(const char *s) {
    size_t n = strlen(g_log);
    snprintf(g_log + n, sizeof g_log - n, "%s", s);
}
static void rec_hex(const char *name, uint32_t v) {
    char buf[32];
    snprintf(buf, sizeof buf, "%s=%08x ", name, (unsigned)v);
    rec(buf);
}
void hw_disable_irq(void) { rec("cpsid "); }
void hw_systick_off(void) { rec("systick "); }
void hw_nvic_clear_all(void) { rec("nvic "); }
void hw_set_vtor(uint32_t addr) { rec_hex("vtor", addr); }
void hw_enable_irq(void) { rec("cpsie "); }
void hw_set_msp(uint32_t sp) { rec_hex("msp", sp); }
void hw_jump(uint32_t pc) { rec_hex("jump", pc); }

static uint32_t g_app[NVEC];
static void good_image(void) {
    memset(g_app, 0xFF, sizeof g_app);
    g_app[0] = 0x20020000u;                 /* top of RAM */
    g_app[1] = APP_ADDR + 4u * NVEC + 0x41u; /* reset handler just past the table, Thumb bit */
}

TEST(valid_image) {
    good_image();
    CHECK_EQ(app_validate(g_app, APP_ADDR, NVEC, &kMap), APP_OK);
    g_app[0] = 0x2001FFF8u; /* any 8-byte aligned top inside RAM */
    CHECK_EQ(app_validate(g_app, APP_ADDR, NVEC, &kMap), APP_OK);
}

TEST(erased_and_bad_stack) {
    good_image();
    g_app[0] = 0xFFFFFFFFu;
    CHECK_EQ(app_validate(g_app, APP_ADDR, NVEC, &kMap), APP_ERASED);
    g_app[0] = 0x20000000u; /* bottom of RAM: an empty stack */
    CHECK_EQ(app_validate(g_app, APP_ADDR, NVEC, &kMap), APP_BAD_SP);
    g_app[0] = 0x20020008u; /* past the end */
    CHECK_EQ(app_validate(g_app, APP_ADDR, NVEC, &kMap), APP_BAD_SP);
    g_app[0] = 0x2001FFFCu; /* only 4-byte aligned */
    CHECK_EQ(app_validate(g_app, APP_ADDR, NVEC, &kMap), APP_BAD_SP);
    g_app[0] = 0x08010000u; /* in flash */
    CHECK_EQ(app_validate(g_app, APP_ADDR, NVEC, &kMap), APP_BAD_SP);
}

TEST(bad_reset_vector) {
    good_image();
    g_app[1] &= ~1u; /* ARM state: hard fault on the first instruction */
    CHECK_EQ(app_validate(g_app, APP_ADDR, NVEC, &kMap), APP_BAD_RESET);
    g_app[1] = 0x08000101u; /* into the bootloader */
    CHECK_EQ(app_validate(g_app, APP_ADDR, NVEC, &kMap), APP_BAD_RESET);
    g_app[1] = APP_ADDR + 0x11u; /* inside the vector table */
    CHECK_EQ(app_validate(g_app, APP_ADDR, NVEC, &kMap), APP_BAD_RESET);
    g_app[1] = 0x08080001u; /* past the end of flash */
    CHECK_EQ(app_validate(g_app, APP_ADDR, NVEC, &kMap), APP_BAD_RESET);
    g_app[1] = APP_ADDR + 4u * NVEC + 1u; /* first word after the table is fine */
    CHECK_EQ(app_validate(g_app, APP_ADDR, NVEC, &kMap), APP_OK);
}

TEST(vtor_alignment) {
    good_image();
    g_app[1] = 0x08009001u;
    CHECK_EQ(app_validate(g_app, APP_ADDR + 0x100u, NVEC, &kMap), APP_BAD_ALIGN); /* 256 < 512 */
    CHECK_EQ(app_validate(g_app, APP_ADDR + 0x200u, NVEC, &kMap), APP_OK);
    CHECK_EQ(app_validate(g_app, APP_ADDR + 0x80u, 16u, &kMap), APP_OK); /* small table: 128 */
    CHECK_EQ(app_validate(g_app, APP_ADDR + 0x40u, 16u, &kMap), APP_BAD_ALIGN);
}

TEST(jump_sequence) {
    good_image();
    g_log[0] = '\0';
    CHECK_EQ(boot_jump(g_app, APP_ADDR, NVEC, &kMap), APP_OK);
    CHECK_STR(g_log, "cpsid systick nvic vtor=08008000 cpsie msp=20020000 jump=080081c9 ");
}

TEST(no_hooks_for_a_bad_image) {
    good_image();
    g_app[0] = 0xFFFFFFFFu;
    g_log[0] = '\0';
    CHECK_EQ(boot_jump(g_app, APP_ADDR, NVEC, &kMap), APP_ERASED);
    CHECK_STR(g_log, "");
}
