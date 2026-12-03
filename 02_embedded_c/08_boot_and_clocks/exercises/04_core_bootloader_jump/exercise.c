/*
 * Exercise 04 - core (30-40 min) - A bootloader that checks the application before jumping to it
 *
 * A bootloader at the start of flash decides whether the application further up is worth
 * starting. A Cortex-M application begins with its vector table: word 0 is the initial stack
 * pointer, word 1 the reset handler's address. Jumping into erased flash or a half-written
 * image hard-faults at once, or worse, runs garbage. So check first:
 *
 *   Check
 *   Status
 *   word 0 is 0xFFFFFFFF (erased flash)
 *   APP_ERASED
 *   word 0 is not in (ram_start, ram_end] or not a multiple of 8
 *   APP_BAD_SP
 *   word 1 doesn't have bit 0 set (Thumb), or its address (bit 0 cleared) is not inside the
 *   application, past its vector table: [app_addr + 4 * num_vectors, flash_end)  APP_BAD_RESET
 *   app_addr isn't aligned for VTOR: to 4 * num_vectors rounded up to a power of two, and at
 *   least 128 bytes                                                             APP_BAD_ALIGN
 *
 * The checks run in that order and the first failure is returned. Then the jump hands the CPU
 * over in a state close to reset, through these hooks (the checks provides them and records the
 * order):
 *
 *     void hw_disable_irq(void);         // PRIMASK = 1
 *     void hw_systick_off(void);         // the bootloader's tick must not fire in the application
 *     void hw_nvic_clear_all(void);      // disable and un-pend every interrupt
 *     void hw_set_vtor(uint32_t addr);   // the application's vector table
 *     void hw_enable_irq(void);          // PRIMASK = 0, as after reset
 *     void hw_set_msp(uint32_t sp);      // the application's initial stack pointer
 *     // branch to the reset handler (bit 0 kept); on target, never returns
 *     void hw_jump(uint32_t pc);
 *
 *     typedef struct { uint32_t flash_start, flash_end, ram_start, ram_end; } mem_map_t;
 *     typedef enum { APP_OK, APP_ERASED, APP_BAD_SP, APP_BAD_RESET, APP_BAD_ALIGN } app_status_t;
 *
 *     // app: the first words of the image as stored at app_addr (a host array stands in for
 *     // flash).
 *     app_status_t app_validate(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
 *                               const mem_map_t *map);
 *
 *     // Validate, and if APP_OK call the hooks in exactly the order listed above. Returns the
 *     // status; calls no hook at all unless the image is valid.
 *     app_status_t boot_jump(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
 *                            const mem_map_t *map);
 *
 * On real hardware the last two steps are a few lines of assembly (msr msp, r0 then bx r1),
 * because C code can't safely run with its stack pointer swapped underneath it.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

app_status_t app_validate(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
                          const mem_map_t *map) {
    /* TODO */
    (void)app_addr;
    (void)num_vectors;
    (void)map;
    return app[0] == 0xFFFFFFFFu ? APP_ERASED : APP_OK;
}

app_status_t boot_jump(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
                       const mem_map_t *map) {
    /* TODO */
    app_status_t st = app_validate(app, app_addr, num_vectors, map);
    hw_set_msp(app[0]);
    hw_jump(app[1]);
    return st;
}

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

/*
 * HINTS (read one at a time)
 *
 * 1. The initial SP is one past the top of the stack, so ram_end itself is a valid value and
 *    ram_start isn't.
 *
 * 2. Round up to a power of two: start at 128 and double while smaller than 4 * num_vectors. The
 *    address is aligned if (app_addr & (align - 1)) == 0.
 *
 * 3. Interrupts off first, so nothing fires half-way. VTOR before interrupts come back on, so a
 *    pending interrupt goes to the application's handler, not the bootloader's. MSP last, right
 *    before the jump.
 */
