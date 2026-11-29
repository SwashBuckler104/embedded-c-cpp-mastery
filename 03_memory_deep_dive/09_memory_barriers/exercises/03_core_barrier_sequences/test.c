#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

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

TEST(fpu_and_mpu) {
    clear();
    g_cpacr = 0x5u;
    fpu_enable();
    CHECK_STR(g_log, "R:CPACR W:CPACR=f00005 DSB ISB");
    clear();
    mpu_enable();
    CHECK_STR(g_log, "W:MPU_CTRL=5 DSB ISB");
}

TEST(sleep) {
    clear();
    idle_sleep();
    CHECK_STR(g_log, "DSB WFI");
}

TEST(dma_doorbell) {
    dma_desc_t d;
    g_mem_base = (uint32_t *)&d;
    clear();
    dma_kick(&d, 0x20000000u, 0x40011004u, 64u);
    /* a DSB is stronger than needed but also correct */
    const int ok = strcmp(g_log, "M0 M1 M2 M3 DMB W:DOORBELL=1") == 0 ||
                   strcmp(g_log, "M0 M1 M2 M3 DSB W:DOORBELL=1") == 0;
    CHECK(ok);
    if (!ok) {
        printf("  got: %s\n", g_log);
    }
    CHECK_EQ(d.ctrl, 1u);
    CHECK_EQ(d.len, 64u);
}

TEST(unprivileged_thread) {
    clear();
    enter_unprivileged_thread(0x20008000u);
    CHECK_STR(g_log, "PSP=20008000 CONTROL=3 ISB");
}

TEST(code_in_ram) {
    uint32_t ram[3] = {0, 0, 0};
    const uint32_t code[3] = {0xBF00BF00u, 0xBF00BF00u, 0x47704770u};
    g_mem_base = ram;
    clear();
    run_from_ram(ram, code, 3, 0x20000001u);
    CHECK_STR(g_log, "M0 M1 M2 DSB ISB JUMP=20000001");
    CHECK_MEM(ram, code, sizeof code);
}
