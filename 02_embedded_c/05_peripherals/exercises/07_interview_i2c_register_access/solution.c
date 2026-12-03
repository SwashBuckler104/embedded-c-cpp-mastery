/*
 * Solution 07 - Read and write sensor registers over I2C
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

/* START (or repeated START) plus address byte; on NACK, release the bus. */
static bool address(uint8_t addr7, bool read) {
    i2c_start();
    if (!i2c_write_byte((uint8_t)((unsigned)addr7 << 1 | (read ? 1u : 0u)))) {
        i2c_stop();
        return false;
    }
    return true;
}

int i2c_read_regs(uint8_t addr7, uint8_t reg, uint8_t *out, size_t n) {
    if (n == 0u || addr7 > 0x7Fu || out == NULL) {
        return I2C_BAD_ARG;
    }
    if (!address(addr7, false)) {
        return I2C_NACK_ADDR;
    }
    if (!i2c_write_byte(reg)) {
        i2c_stop();
        return I2C_NACK_DATA;
    }
    if (!address(addr7, true)) { /* repeated START: no STOP in between */
        return I2C_NACK_ADDR;
    }
    for (size_t i = 0; i < n; i++) {
        out[i] = i2c_read_byte(i + 1u < n); /* NACK the last byte */
    }
    i2c_stop();
    return I2C_OK;
}

int i2c_write_reg(uint8_t addr7, uint8_t reg, uint8_t value) {
    if (addr7 > 0x7Fu) {
        return I2C_BAD_ARG;
    }
    if (!address(addr7, false)) {
        return I2C_NACK_ADDR;
    }
    if (!i2c_write_byte(reg) || !i2c_write_byte(value)) {
        i2c_stop();
        return I2C_NACK_DATA;
    }
    i2c_stop();
    return I2C_OK;
}

/* ============ CHECKS (same as exercise.c) ============ */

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
