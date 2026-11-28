#include <string.h>

#include "api.h"
#include "emb_test.h"

/* --- simulated I2C bus with one sensor at 0x68 (an IMU-like register map) --- */
#define DEV 0x68u
static uint8_t g_regs[256];
static enum { IDLE, ADDR, REG, WRITE_DATA, READ_DATA, IGNORE } g_state;
static int g_owned;           /* between START and STOP */
static unsigned g_violations; /* protocol errors seen by the "slave" */
static unsigned g_starts, g_stops, g_repeated;
static uint8_t g_ptr;
static int g_last_was_nack;
static int g_nack_reg_writes; /* make the device NACK the register byte */

void i2c_start(void) {
    if (g_owned) {
        g_repeated++;
    }
    g_starts++;
    g_owned = 1;
    g_state = ADDR;
}

void i2c_stop(void) {
    if (!g_owned) {
        g_violations++; /* STOP without START */
    }
    if (g_state == READ_DATA && !g_last_was_nack) {
        g_violations++; /* the master didn't NACK the last byte it read */
    }
    g_stops++;
    g_owned = 0;
    g_state = IDLE;
}

bool i2c_write_byte(uint8_t b) {
    if (!g_owned) {
        g_violations++;
        return false;
    }
    switch (g_state) {
    case ADDR:
        if ((b >> 1) != DEV) {
            g_state = IGNORE;
            return false; /* nobody home: NACK */
        }
        g_state = (b & 1u) ? READ_DATA : REG;
        g_last_was_nack = 0;
        return true;
    case REG:
        if (g_nack_reg_writes) {
            return false;
        }
        g_ptr = b;
        g_state = WRITE_DATA;
        return true;
    case WRITE_DATA:
        g_regs[g_ptr++] = b;
        return true;
    default:
        g_violations++; /* writing during a read, or after a NACK */
        return false;
    }
}

uint8_t i2c_read_byte(bool ack) {
    if (!g_owned || g_state != READ_DATA || g_last_was_nack) {
        g_violations++; /* reading without addressing, or after NACKing */
        return 0xFF;
    }
    g_last_was_nack = !ack;
    return g_regs[g_ptr++];
}

static void reset_bus(void) {
    g_state = IDLE;
    g_owned = 0;
    g_violations = g_starts = g_stops = g_repeated = 0;
    g_nack_reg_writes = 0;
    for (int i = 0; i < 256; i++) {
        g_regs[i] = (uint8_t)(i * 3 + 1);
    }
}

TEST(read_burst_uses_repeated_start_and_nacks_the_last_byte) {
    reset_bus();
    uint8_t out[6];
    CHECK_EQ(i2c_read_regs(DEV, 0x3B, out, 6), I2C_OK); /* e.g. accel X/Y/Z, big-endian */
    for (int i = 0; i < 6; i++) {
        CHECK_EQ(out[i], (uint8_t)((0x3B + i) * 3 + 1));
    }
    CHECK_EQ(g_starts, 2);
    CHECK_EQ(g_repeated, 1);
    CHECK_EQ(g_stops, 1);
    CHECK_EQ(g_violations, 0);
    CHECK(!g_owned);
}

TEST(single_register_read_and_write) {
    reset_bus();
    CHECK_EQ(i2c_write_reg(DEV, 0x6B, 0x00), I2C_OK); /* wake the device */
    CHECK_EQ(g_regs[0x6B], 0x00);
    uint8_t v = 0xAA;
    CHECK_EQ(i2c_read_regs(DEV, 0x6B, &v, 1), I2C_OK);
    CHECK_EQ(v, 0x00);
    CHECK_EQ(g_violations, 0);
    CHECK_EQ(g_stops, 2);
}

TEST(nack_on_address_releases_the_bus) {
    reset_bus();
    uint8_t out[2];
    CHECK_EQ(i2c_read_regs(0x50, 0x00, out, 2), I2C_NACK_ADDR);
    CHECK_EQ(g_stops, 1);
    CHECK(!g_owned);
    CHECK_EQ(i2c_write_reg(0x51, 0, 0), I2C_NACK_ADDR);
    CHECK_EQ(g_stops, 2);
    CHECK_EQ(g_violations, 0);
}

TEST(nack_on_register_releases_the_bus) {
    reset_bus();
    g_nack_reg_writes = 1;
    uint8_t out[1];
    CHECK_EQ(i2c_read_regs(DEV, 0x10, out, 1), I2C_NACK_DATA);
    CHECK_EQ(i2c_write_reg(DEV, 0x10, 5), I2C_NACK_DATA);
    CHECK_EQ(g_stops, 2);
    CHECK(!g_owned);
    CHECK_EQ(g_violations, 0);
}

TEST(bad_arguments_touch_nothing) {
    reset_bus();
    uint8_t out[1];
    CHECK_EQ(i2c_read_regs(DEV, 0, out, 0), I2C_BAD_ARG);
    CHECK_EQ(i2c_read_regs(0x80, 0, out, 1), I2C_BAD_ARG);
    CHECK_EQ(i2c_read_regs(DEV, 0, NULL, 1), I2C_BAD_ARG);
    CHECK_EQ(i2c_write_reg(0xFF, 0, 0), I2C_BAD_ARG);
    CHECK_EQ(g_starts, 0);
}
