#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

/* 1 KiB of simulated target RAM at 0x20000000. */
#define RAM_BASE 0x20000000u
static uint32_t g_ram[256];
static uint32_t read32(uint32_t addr) {
    if (addr < RAM_BASE || addr - RAM_BASE >= sizeof g_ram || (addr & 3u) != 0u) {
        return 0xDEADBEEFu;
    }
    return g_ram[(addr - RAM_BASE) / 4u];
}
static void put_frame(uint32_t addr, const uint32_t w[8]) {
    memcpy(&g_ram[(addr - RAM_BASE) / 4u], w, 8 * sizeof(uint32_t));
}

TEST(task_fault_on_psp) {
    const uint32_t w[8] = {1, 2, 3, 4, 0xC, 0x08001235u, 0x08001240u, 0x21000000u};
    put_frame(0x20000100u, w);
    fault_info_t f;
    REQUIRE(fault_decode(0xFFFFFFFDu, 0x20000300u, 0x20000100u, read32, &f));
    CHECK(f.used_psp);
    CHECK(f.thread_mode);
    CHECK(!f.fp_frame);
    CHECK_EQ(f.frame_addr, 0x20000100u);
    CHECK_EQ(f.r0, 1u);
    CHECK_EQ(f.r3, 4u);
    CHECK_EQ(f.r12, 0xCu);
    CHECK_EQ(f.lr, 0x08001235u);
    CHECK_EQ(f.pc, 0x08001240u);
    CHECK_EQ(f.xpsr, 0x21000000u);
    CHECK_EQ(f.sp_before, 0x20000120u);
}

TEST(bare_metal_fault_on_msp_with_alignment_padding) {
    const uint32_t w[8] = {0, 0, 0, 0, 0, 0x080004A1u, 0x080004B6u, 0x01000200u};
    put_frame(0x20000200u, w);
    fault_info_t f;
    REQUIRE(fault_decode(0xFFFFFFF9u, 0x20000200u, 0x20000100u, read32, &f));
    CHECK(!f.used_psp);
    CHECK(f.thread_mode);
    CHECK_EQ(f.pc, 0x080004B6u);
    CHECK_EQ(f.sp_before, 0x20000224u); /* 0x20 frame + 4 bytes of padding */
}

TEST(extended_frame_and_handler_mode) {
    const uint32_t w[8] = {9, 8, 7, 6, 5, 0x08002001u, 0x08002010u, 0x61000000u};
    put_frame(0x20000080u, w);
    fault_info_t f;
    REQUIRE(fault_decode(0xFFFFFFEDu, 0x20000300u, 0x20000080u, read32, &f));
    CHECK(f.fp_frame);
    CHECK(f.used_psp);
    CHECK_EQ(f.sp_before, 0x200000E8u); /* 0x68-byte extended frame */
    put_frame(0x20000300u, w);
    REQUIRE(fault_decode(0xFFFFFFF1u, 0x20000300u, 0x20000080u, read32, &f));
    CHECK(!f.thread_mode); /* a fault inside an interrupt handler */
    CHECK(!f.used_psp);
    CHECK(!f.fp_frame);
    CHECK_EQ(f.r0, 9u);
    REQUIRE(fault_decode(0xFFFFFFE1u, 0x20000300u, 0x20000080u, read32, &f));
    CHECK(f.fp_frame && !f.thread_mode);
    REQUIRE(fault_decode(0xFFFFFFE9u, 0x20000300u, 0x20000080u, read32, &f));
    CHECK(f.fp_frame && f.thread_mode && !f.used_psp);
}

TEST(invalid_exc_return) {
    fault_info_t f;
    memset(&f, 0x5A, sizeof f);
    CHECK(!fault_decode(0xFFFFFFF5u, 0x20000100u, 0x20000100u, read32, &f));
    CHECK(!fault_decode(0x08001234u, 0x20000100u, 0x20000100u, read32, &f));
    CHECK(!fault_decode(0xFFFFFF79u, 0x20000100u, 0x20000100u, read32, &f));
    CHECK(!fault_decode(0xFFFFFFFFu, 0x20000100u, 0x20000100u, read32, &f));
    CHECK_EQ(f.pc, 0x5A5A5A5Au);
}

TEST(cfsr_causes) {
    CHECK_STR(cfsr_cause(0x00020000u), "INVSTATE");     /* jumped to an address without bit 0 */
    CHECK_STR(cfsr_cause(0x00008200u), "PRECISERR");    /* BFARVALID is not a cause */
    CHECK_STR(cfsr_cause(0x00000082u), "DACCVIOL");     /* MMARVALID is not a cause */
    CHECK_STR(cfsr_cause(0x02000000u), "DIVBYZERO");
    CHECK_STR(cfsr_cause(0x01000000u), "UNALIGNED");
    CHECK_STR(cfsr_cause(0x00080000u), "NOCP");         /* FPU not enabled */
    CHECK_STR(cfsr_cause(0x00001000u), "STKERR");       /* stack overflow while stacking */
    CHECK_STR(cfsr_cause(0x00000010u), "MSTKERR");
    CHECK_STR(cfsr_cause(0x00000080u), "NONE");
    CHECK_STR(cfsr_cause(0u), "NONE");
    CHECK_STR(cfsr_cause(0x00010001u), "IACCVIOL");     /* lowest bit wins */
}
