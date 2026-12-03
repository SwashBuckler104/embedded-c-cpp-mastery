/*
 * Solution 04 - A bootloader that checks the application before jumping to it
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint32_t flash_start, flash_end, ram_start, ram_end;
} mem_map_t;

typedef enum { APP_OK, APP_ERASED, APP_BAD_SP, APP_BAD_RESET, APP_BAD_ALIGN } app_status_t;

/* Hardware hooks, provided in the CHECKS section below.
 * On target they are CMSIS intrinsics and register writes. */
void hw_disable_irq(void);
void hw_systick_off(void);
void hw_nvic_clear_all(void);
void hw_set_vtor(uint32_t addr);
void hw_enable_irq(void);
void hw_set_msp(uint32_t sp);
void hw_jump(uint32_t pc);

/* ===================== SOLUTION ===================== */

static uint32_t vtor_alignment(uint32_t num_vectors) {
    const uint64_t size = 4ull * num_vectors;
    uint64_t align = 128u;
    while (align < size) {
        align <<= 1;
    }
    return (uint32_t)align;
}

app_status_t app_validate(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
                          const mem_map_t *map) {
    const uint32_t sp = app[0];
    const uint32_t reset = app[1];
    if (sp == 0xFFFFFFFFu) {
        return APP_ERASED;
    }
    if (sp <= map->ram_start || sp > map->ram_end || (sp & 7u) != 0u) {
        return APP_BAD_SP;
    }
    const uint64_t code_start = (uint64_t)app_addr + 4ull * num_vectors;
    const uint32_t target = reset & ~1u;
    if ((reset & 1u) == 0u || target < code_start || target >= map->flash_end) {
        return APP_BAD_RESET;
    }
    if ((app_addr & (vtor_alignment(num_vectors) - 1u)) != 0u) {
        return APP_BAD_ALIGN;
    }
    return APP_OK;
}

app_status_t boot_jump(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
                       const mem_map_t *map) {
    const app_status_t st = app_validate(app, app_addr, num_vectors, map);
    if (st != APP_OK) {
        return st;
    }
    hw_disable_irq();
    hw_systick_off();
    hw_nvic_clear_all();
    hw_set_vtor(app_addr);
    hw_enable_irq();
    hw_set_msp(app[0]);
    hw_jump(app[1]);
    return APP_OK;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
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

static void test_valid_image(void) {
    good_image();
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_OK, __LINE__);
    g_app[0] = 0x2001FFF8u; /* any 8-byte aligned top inside RAM */
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_OK, __LINE__);
}

static void test_erased_and_bad_stack(void) {
    good_image();
    g_app[0] = 0xFFFFFFFFu;
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_ERASED,
             __LINE__);
    g_app[0] = 0x20000000u; /* bottom of RAM: an empty stack */
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_BAD_SP,
             __LINE__);
    g_app[0] = 0x20020008u; /* past the end */
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_BAD_SP,
             __LINE__);
    g_app[0] = 0x2001FFFCu; /* only 4-byte aligned */
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_BAD_SP,
             __LINE__);
    g_app[0] = 0x08010000u; /* in flash */
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_BAD_SP,
             __LINE__);
}

static void test_bad_reset_vector(void) {
    good_image();
    g_app[1] &= ~1u; /* ARM state: hard fault on the first instruction */
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_BAD_RESET,
             __LINE__);
    g_app[1] = 0x08000101u; /* into the bootloader */
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_BAD_RESET,
             __LINE__);
    g_app[1] = APP_ADDR + 0x11u; /* inside the vector table */
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_BAD_RESET,
             __LINE__);
    g_app[1] = 0x08080001u; /* past the end of flash */
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_BAD_RESET,
             __LINE__);
    g_app[1] = APP_ADDR + 4u * NVEC + 1u; /* first word after the table is fine */
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_OK, __LINE__);
}

static void test_vtor_alignment(void) {
    good_image();
    g_app[1] = 0x08009001u;
    /* 256 < 512 */
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR + 0x100u, NVEC, &kMap),
             (uintmax_t)APP_BAD_ALIGN, __LINE__);
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR + 0x200u, NVEC, &kMap), (uintmax_t)APP_OK,
             __LINE__);
    /* small table: 128 */
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR + 0x80u, 16u, &kMap), (uintmax_t)APP_OK,
             __LINE__);
    check_eq((uintmax_t)app_validate(g_app, APP_ADDR + 0x40u, 16u, &kMap), (uintmax_t)APP_BAD_ALIGN,
             __LINE__);
}

static void test_jump_sequence(void) {
    good_image();
    g_log[0] = '\0';
    check_eq((uintmax_t)boot_jump(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_OK, __LINE__);
    check_str(g_log, "cpsid systick nvic vtor=08008000 cpsie msp=20020000 jump=080081c9 ",
              __LINE__);
}

static void test_no_hooks_for_a_bad_image(void) {
    good_image();
    g_app[0] = 0xFFFFFFFFu;
    g_log[0] = '\0';
    check_eq((uintmax_t)boot_jump(g_app, APP_ADDR, NVEC, &kMap), (uintmax_t)APP_ERASED, __LINE__);
    check_str(g_log, "", __LINE__);
}

int main(void) {
    run("valid image", test_valid_image);
    run("erased and bad stack", test_erased_and_bad_stack);
    run("bad reset vector", test_bad_reset_vector);
    run("vtor alignment", test_vtor_alignment);
    run("jump sequence", test_jump_sequence);
    run("no hooks for a bad image", test_no_hooks_for_a_bad_image);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
