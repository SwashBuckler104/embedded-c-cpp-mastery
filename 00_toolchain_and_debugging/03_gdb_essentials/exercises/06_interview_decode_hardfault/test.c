#include <string.h>

#include "api.h"
#include "emb_test.h"

static const exc_frame_t kFrame = {.lr = 0x08001235u, .pc = 0x08001240u, .xpsr = 0x01000000u};

TEST(null_function_pointer_call) {
    /* Calling a NULL function pointer: branch to 0 with bit 0 clear. */
    fault_regs_t r = {.cfsr = 1u << 17, .hfsr = 1u << 30};
    exc_frame_t f = kFrame;
    f.pc = 0x00000000u;
    f.xpsr = 0x00000000u; /* T bit clear */
    fault_report_t rep;
    decode_fault(&r, &f, &rep);
    REQUIRE(rep.count == 2);
    CHECK_STR(rep.reasons[0], "FORCED");
    CHECK_STR(rep.reasons[1], "INVSTATE");
    CHECK(rep.thumb_bit_clear);
    CHECK(!rep.has_fault_address);
    CHECK_EQ(rep.pc, 0);
}

TEST(precise_bus_fault_with_address) {
    fault_regs_t r = {.cfsr = (1u << 9) | (1u << 15), .hfsr = 1u << 30, .bfar = 0x40023C14u};
    fault_report_t rep;
    decode_fault(&r, &kFrame, &rep);
    REQUIRE(rep.count == 2);
    CHECK_STR(rep.reasons[1], "PRECISERR");
    CHECK(rep.has_fault_address);
    CHECK_EQ(rep.fault_address, 0x40023C14u);
    CHECK_EQ(rep.pc, 0x08001240u);
    CHECK_EQ(rep.lr, 0x08001235u);
    CHECK(!rep.thumb_bit_clear);
}

TEST(mmfar_takes_priority_and_order_is_fixed) {
    fault_regs_t r = {
        .cfsr = (1u << 25) | (1u << 1) | (1u << 7) | (1u << 15) | (1u << 12),
        .mmfar = 0x20000000u,
        .bfar = 0x60000000u,
    };
    fault_report_t rep;
    decode_fault(&r, &kFrame, &rep);
    REQUIRE(rep.count == 3);
    CHECK_STR(rep.reasons[0], "DACCVIOL");
    CHECK_STR(rep.reasons[1], "STKERR");
    CHECK_STR(rep.reasons[2], "DIVBYZERO");
    CHECK_EQ(rep.fault_address, 0x20000000u);
}

TEST(valid_bits_are_not_reasons) {
    fault_regs_t r = {.cfsr = (1u << 7) | (1u << 15), .mmfar = 4u};
    fault_report_t rep;
    decode_fault(&r, &kFrame, &rep);
    CHECK_EQ(rep.count, 0);
    CHECK(rep.has_fault_address);
}

TEST(every_documented_bit) {
    fault_regs_t r = {.cfsr = 0x031F1F1Bu, .hfsr = 0x40000002u};
    fault_report_t rep;
    decode_fault(&r, &kFrame, &rep);
    CHECK_EQ(rep.count, 17);
    REQUIRE(rep.count == 17);
    CHECK_STR(rep.reasons[0], "FORCED");
    CHECK_STR(rep.reasons[1], "VECTTBL");
    CHECK_STR(rep.reasons[16], "DIVBYZERO");
}
