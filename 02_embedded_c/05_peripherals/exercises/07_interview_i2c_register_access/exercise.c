/*
 * Exercise 07 - interview (30-40 min) - Read and write sensor registers over I2C
 *
 * "Read N registers from an I2C sensor, starting at register reg." The bus-level sequence is
 * the interview: a write of the register address, a repeated START (not a STOP), a read, ACKing
 * every byte except the last, then STOP. And on any NACK, release the bus with a STOP.
 *
 *      read:   S  [addr<<1 | 0] A  [reg] A  Sr  [addr<<1 | 1] A  [d0] A  [d1] A ... [dn-1] N  P
 *      write:  S  [addr<<1 | 0] A  [reg] A  [value] A  P
 *              S = START, Sr = repeated START, P = STOP, A = ACK, N = NACK (sent by the master)
 *
 * The bus primitives are provided in the CHECKS section, which simulates a sensor at a 7-bit
 * address and
 * checks the protocol:
 *
 *     void    i2c_start(void);           // START, or a repeated START if the bus is already ours
 *     void    i2c_stop(void);
 *     bool    i2c_write_byte(uint8_t b); // returns true if the slave ACKed
 *     // ack = true to ask for more, false (NACK) on the last byte
 *     uint8_t i2c_read_byte(bool ack);
 *
 *     // 0, or an error below
 *     int i2c_read_regs(uint8_t addr7, uint8_t reg, uint8_t *out, size_t n);
 *     int i2c_write_reg(uint8_t addr7, uint8_t reg, uint8_t value);
 *     enum { I2C_OK = 0, I2C_NACK_ADDR = -1, I2C_NACK_DATA = -2, I2C_BAD_ARG = -3 };
 *
 * RULES
 *   - Every transaction that started ends with exactly one STOP, including after a NACK.
 *   - n == 0, addr7 > 0x7F and a NULL out with n > 0 are I2C_BAD_ARG (no bus activity).
 *   - A NACK on an address byte is I2C_NACK_ADDR. A NACK on the register or data byte is
 *     I2C_NACK_DATA.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Bus primitives, provided in the CHECKS section. */
void i2c_start(void);
void i2c_stop(void);
bool i2c_write_byte(uint8_t b);
uint8_t i2c_read_byte(bool ack);

enum { I2C_OK = 0, I2C_NACK_ADDR = -1, I2C_NACK_DATA = -2, I2C_BAD_ARG = -3 };

/* ===================== YOUR CODE ===================== */

int i2c_read_regs(uint8_t addr7, uint8_t reg, uint8_t *out, size_t n) {
    /* TODO */
    (void)addr7;
    (void)reg;
    (void)out;
    (void)n;
    return I2C_BAD_ARG;
}

int i2c_write_reg(uint8_t addr7, uint8_t reg, uint8_t value) {
    /* TODO */
    (void)addr7;
    (void)reg;
    (void)value;
    return I2C_BAD_ARG;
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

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

static void test_read_burst_uses_repeated_start_and_nacks_the_last_byte(void) {
    reset_bus();
    uint8_t out[6];
    /* e.g. accel X/Y/Z, big-endian */
    check_eq((uintmax_t)i2c_read_regs(DEV, 0x3B, out, 6), (uintmax_t)I2C_OK, __LINE__);
    for (int i = 0; i < 6; i++) {
        check_eq((uintmax_t)out[i], (uintmax_t)((uint8_t)((0x3B + i) * 3 + 1)), __LINE__);
    }
    check_eq((uintmax_t)g_starts, 2, __LINE__);
    check_eq((uintmax_t)g_repeated, 1, __LINE__);
    check_eq((uintmax_t)g_stops, 1, __LINE__);
    check_eq((uintmax_t)g_violations, 0, __LINE__);
    check(!g_owned, __LINE__);
}

static void test_single_register_read_and_write(void) {
    reset_bus();
    /* wake the device */
    check_eq((uintmax_t)i2c_write_reg(DEV, 0x6B, 0x00), (uintmax_t)I2C_OK, __LINE__);
    check_eq((uintmax_t)g_regs[0x6B], 0x00, __LINE__);
    uint8_t v = 0xAA;
    check_eq((uintmax_t)i2c_read_regs(DEV, 0x6B, &v, 1), (uintmax_t)I2C_OK, __LINE__);
    check_eq((uintmax_t)v, 0x00, __LINE__);
    check_eq((uintmax_t)g_violations, 0, __LINE__);
    check_eq((uintmax_t)g_stops, 2, __LINE__);
}

static void test_nack_on_address_releases_the_bus(void) {
    reset_bus();
    uint8_t out[2];
    check_eq((uintmax_t)i2c_read_regs(0x50, 0x00, out, 2), (uintmax_t)I2C_NACK_ADDR, __LINE__);
    check_eq((uintmax_t)g_stops, 1, __LINE__);
    check(!g_owned, __LINE__);
    check_eq((uintmax_t)i2c_write_reg(0x51, 0, 0), (uintmax_t)I2C_NACK_ADDR, __LINE__);
    check_eq((uintmax_t)g_stops, 2, __LINE__);
    check_eq((uintmax_t)g_violations, 0, __LINE__);
}

static void test_nack_on_register_releases_the_bus(void) {
    reset_bus();
    g_nack_reg_writes = 1;
    uint8_t out[1];
    check_eq((uintmax_t)i2c_read_regs(DEV, 0x10, out, 1), (uintmax_t)I2C_NACK_DATA, __LINE__);
    check_eq((uintmax_t)i2c_write_reg(DEV, 0x10, 5), (uintmax_t)I2C_NACK_DATA, __LINE__);
    check_eq((uintmax_t)g_stops, 2, __LINE__);
    check(!g_owned, __LINE__);
    check_eq((uintmax_t)g_violations, 0, __LINE__);
}

static void test_bad_arguments_touch_nothing(void) {
    reset_bus();
    uint8_t out[1];
    check_eq((uintmax_t)i2c_read_regs(DEV, 0, out, 0), (uintmax_t)I2C_BAD_ARG, __LINE__);
    check_eq((uintmax_t)i2c_read_regs(0x80, 0, out, 1), (uintmax_t)I2C_BAD_ARG, __LINE__);
    check_eq((uintmax_t)i2c_read_regs(DEV, 0, NULL, 1), (uintmax_t)I2C_BAD_ARG, __LINE__);
    check_eq((uintmax_t)i2c_write_reg(0xFF, 0, 0), (uintmax_t)I2C_BAD_ARG, __LINE__);
    check_eq((uintmax_t)g_starts, 0, __LINE__);
}

int main(void) {
    run("read burst uses repeated start and nacks the last byte",
        test_read_burst_uses_repeated_start_and_nacks_the_last_byte);
    run("single register read and write", test_single_register_read_and_write);
    run("nack on address releases the bus", test_nack_on_address_releases_the_bus);
    run("nack on register releases the bus", test_nack_on_register_releases_the_bus);
    run("bad arguments touch nothing", test_bad_arguments_touch_nothing);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Write a helper that sends the START and an address byte, and issues the STOP itself if the
 *    address is NACKed.
 *
 * 2. Read loop: out[i] = i2c_read_byte(i + 1 < n);, so only the last byte is NACKed.
 *
 * 3. Use a single exit path for errors after the START (goto fail; or a small helper), so the STOP
 *    can't be forgotten.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why a repeated START rather than STOP + START? (Another master could grab the bus, and some
 *     devices reset their register pointer on STOP.)
 *   - What is clock stretching, and how would a bit-banged master handle it?
 *   - How do you recover a bus where a slave holds SDA low after a reset? (Clock out up to 9
 *     pulses on SCL, then STOP.)
 */
