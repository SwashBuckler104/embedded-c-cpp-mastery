/*
 * Exercise 03 - core (30 min) - Write the barrier sequences
 *
 * Write the system-level routines below with the barriers the architecture requires. They run
 * against a mock of the CMSIS layer that records every register access and barrier, so the checks
 * can check the order. Use only the provided operations.
 *
 *     // provided (mocked by the checks)
 *     uint32_t reg_read(uint32_t addr);
 *     void reg_write(uint32_t addr, uint32_t value);
 *     void mem_write32(uint32_t *p, uint32_t value); // a store to normal RAM
 *     void cpu_dmb(void);
 *     void cpu_dsb(void);
 *     void cpu_isb(void);
 *     void cpu_wfi(void);
 *     void cpu_set_psp(uint32_t value);
 *     void cpu_set_control(uint32_t value);
 *     void cpu_jump(uint32_t address);
 *
 *   Function                              What it must do
 *   fpu_enable()                          set bits 20-23 of SCB_CPACR (read-modify-write); then
 *   the FPU must be usable by the very next instruction
 *   mpu_enable()                          write `MPU_CTRL = MPU_CTRL_PRIVDEFENA \
 *   MPU_CTRL_ENABLE`; then the new permissions must apply to the next instruction
 *   idle_sleep()                          complete all outstanding memory accesses, then WFI
 *   dma_kick(desc, src, dst, len)         write desc->src, desc->dst, desc->len and desc->ctrl
 *   = 1 (in that order, with mem_write32), make them visible to the DMA engine, then write 1 to
 *   DMA_DOORBELL
 *   enter_unprivileged_thread(psp_top)    set PSP, then CONTROL = 3 (use PSP, unprivileged),
 *   then make sure the next instruction runs with the new CONTROL
 *   run_from_ram(dst, src, words, entry)  copy words words with mem_write32, make the new code
 *   visible to instruction fetch, then cpu_jump(entry)
 *
 * Use the weakest barrier that's correct; the checks accept a DSB where a DMB is enough, but no
 * missing barriers and no barriers in the wrong place.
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

#define SCB_CPACR 0xE000ED88u
#define MPU_CTRL 0xE000ED94u
#define MPU_CTRL_ENABLE 0x1u
#define MPU_CTRL_PRIVDEFENA 0x4u
#define DMA_DOORBELL 0x40026000u

typedef struct {
    uint32_t src, dst, len, ctrl;
} dma_desc_t;

/* Provided by the platform (mocked by the checks). */
uint32_t reg_read(uint32_t addr);
void reg_write(uint32_t addr, uint32_t value);
void mem_write32(uint32_t *p, uint32_t value);
void cpu_dmb(void);
void cpu_dsb(void);
void cpu_isb(void);
void cpu_wfi(void);
void cpu_set_psp(uint32_t value);
void cpu_set_control(uint32_t value);
void cpu_jump(uint32_t address);

/* ===================== YOUR CODE ===================== */

/* TODO: every function below is missing its barriers */

void fpu_enable(void) { reg_write(SCB_CPACR, reg_read(SCB_CPACR) | (0xFu << 20)); }

void mpu_enable(void) { reg_write(MPU_CTRL, MPU_CTRL_PRIVDEFENA | MPU_CTRL_ENABLE); }

void idle_sleep(void) { cpu_wfi(); }

void dma_kick(dma_desc_t *desc, uint32_t src, uint32_t dst, uint32_t len) {
    mem_write32(&desc->src, src);
    mem_write32(&desc->dst, dst);
    mem_write32(&desc->len, len);
    mem_write32(&desc->ctrl, 1u);
    reg_write(DMA_DOORBELL, 1u);
}

void enter_unprivileged_thread(uint32_t psp_top) {
    cpu_set_psp(psp_top);
    cpu_set_control(3u);
}

void run_from_ram(uint32_t *dst, const uint32_t *src, size_t words, uint32_t entry) {
    for (size_t i = 0; i < words; i++) {
        mem_write32(&dst[i], src[i]);
    }
    cpu_jump(entry);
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

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
        failures++;
        return 0;
    }
    return 1;
}

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static char g_log[512];
static uint32_t g_cpacr;

static void rec(const char *s) {
    const size_t n = strlen(g_log);
    snprintf(g_log + n, sizeof g_log - n, "%s%s", n ? " " : "", s);
}
static const char *name_of(uint32_t addr) {
    switch (addr) {
    case SCB_CPACR: return "CPACR";
    case MPU_CTRL: return "MPU_CTRL";
    case DMA_DOORBELL: return "DOORBELL";
    default: return "?";
    }
}

uint32_t reg_read(uint32_t addr) {
    char b[32];
    snprintf(b, sizeof b, "R:%s", name_of(addr));
    rec(b);
    return addr == SCB_CPACR ? g_cpacr : 0u;
}
void reg_write(uint32_t addr, uint32_t value) {
    char b[48];
    snprintf(b, sizeof b, "W:%s=%x", name_of(addr), (unsigned)value);
    rec(b);
    if (addr == SCB_CPACR) {
        g_cpacr = value;
    }
}
static uint32_t *g_mem_base;
void mem_write32(uint32_t *p, uint32_t value) {
    char b[32];
    snprintf(b, sizeof b, "M%d", (int)(p - g_mem_base));
    rec(b);
    *p = value;
}
void cpu_dmb(void) { rec("DMB"); }
void cpu_dsb(void) { rec("DSB"); }
void cpu_isb(void) { rec("ISB"); }
void cpu_wfi(void) { rec("WFI"); }
void cpu_set_psp(uint32_t value) {
    char b[32];
    snprintf(b, sizeof b, "PSP=%x", (unsigned)value);
    rec(b);
}
void cpu_set_control(uint32_t value) {
    char b[32];
    snprintf(b, sizeof b, "CONTROL=%x", (unsigned)value);
    rec(b);
}
void cpu_jump(uint32_t address) {
    char b[32];
    snprintf(b, sizeof b, "JUMP=%x", (unsigned)address);
    rec(b);
}

static void clear(void) { g_log[0] = '\0'; }

static void test_fpu_and_mpu(void) {
    clear();
    g_cpacr = 0x5u;
    fpu_enable();
    check_str(g_log, "R:CPACR W:CPACR=f00005 DSB ISB", __LINE__);
    clear();
    mpu_enable();
    check_str(g_log, "W:MPU_CTRL=5 DSB ISB", __LINE__);
}

static void test_sleep(void) {
    clear();
    idle_sleep();
    check_str(g_log, "DSB WFI", __LINE__);
}

static void test_dma_doorbell(void) {
    dma_desc_t d;
    g_mem_base = (uint32_t *)&d;
    clear();
    dma_kick(&d, 0x20000000u, 0x40011004u, 64u);
    /* a DSB is stronger than needed but also correct */
    const int ok = strcmp(g_log, "M0 M1 M2 M3 DMB W:DOORBELL=1") == 0 ||
                   strcmp(g_log, "M0 M1 M2 M3 DSB W:DOORBELL=1") == 0;
    check(ok, __LINE__);
    if (!ok) {
        printf("  got: %s\n", g_log);
    }
    check_eq((uintmax_t)d.ctrl, 1u, __LINE__);
    check_eq((uintmax_t)d.len, 64u, __LINE__);
}

static void test_unprivileged_thread(void) {
    clear();
    enter_unprivileged_thread(0x20008000u);
    check_str(g_log, "PSP=20008000 CONTROL=3 ISB", __LINE__);
}

static void test_code_in_ram(void) {
    uint32_t ram[3] = {0, 0, 0};
    const uint32_t code[3] = {0xBF00BF00u, 0xBF00BF00u, 0x47704770u};
    g_mem_base = ram;
    clear();
    run_from_ram(ram, code, 3, 0x20000001u);
    check_str(g_log, "M0 M1 M2 DSB ISB JUMP=20000001", __LINE__);
    check_mem(ram, code, sizeof code, __LINE__);
}

int main(void) {
    run("fpu and mpu", test_fpu_and_mpu);
    run("sleep", test_sleep);
    run("dma doorbell", test_dma_doorbell);
    run("unprivileged thread", test_unprivileged_thread);
    run("code in ram", test_code_in_ram);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Context changes that affect instruction execution (MPU, FPU enable, CONTROL, new code) need
 *    the write to complete and the pipeline to refetch: DSB then ISB, or just ISB after MSR
 *    CONTROL.
 *
 * 2. The DMA doorbell only needs the descriptor stores to be ordered before it: a DMB between the
 *    last descriptor store and the doorbell write.
 */
