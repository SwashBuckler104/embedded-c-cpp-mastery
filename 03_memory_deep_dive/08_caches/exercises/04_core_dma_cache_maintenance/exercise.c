/*
 * Exercise 04 - core (30-40 min) - Cache maintenance around DMA
 *
 * On a core with a write-back data cache (Cortex-M7, Cortex-A), the CPU and a DMA engine can
 * see different data at the same address: the CPU reads and writes through the cache, while DMA
 * reads and writes RAM directly. Unless software keeps them in step, DMA transmits stale data
 * and the CPU reads stale receive buffers. The checks simulate exactly that: a write-back,
 * write-allocate cache with 32-byte lines in front of RAM, a DMA engine that bypasses it, and
 * the maintenance operations a real core offers (CMSIS: SCB_CleanDCache_by_Addr,
 * SCB_InvalidateDCache_by_Addr):
 *
 *     // write dirty lines back to RAM; keep them
 *     void dcache_clean(uint32_t addr, size_t len);
 *     void dcache_invalidate(uint32_t addr, size_t len); // drop lines WITHOUT writing them back
 *     void dma_hw_tx(uint32_t addr, size_t len);         // DMA reads RAM and sends it
 *     void dma_hw_rx(uint32_t addr, size_t len);         // DMA starts writing RAM
 *
 * Each maintenance call acts on every line that overlaps [addr, addr + len). Implement:
 *
 *     #define DCACHE_LINE 32u
 *
 *     // A buffer DMA may use: non-empty, starting on a line boundary, a whole number of lines
 *     // long.
 *     bool dma_buf_ok(uint32_t addr, size_t len);
 *
 *     // Transmit: make RAM hold what the CPU wrote, then start the DMA. -1 for a bad buffer,
 *     // with no maintenance and no DMA.
 *     int dma_send(uint32_t addr, size_t len);
 *
 *     // Receive: make sure no line of the buffer can later be written back over the DMA's data,
 *     // then start the DMA. -1 for a bad buffer.
 *     int dma_recv_start(uint32_t addr, size_t len);
 *
 *     // After the DMA completes: make sure the CPU's next reads come from RAM, not from lines
 *     // the core may have fetched (speculatively, or by a stray read) during the transfer.
 *     void dma_recv_done(uint32_t addr, size_t len);
 *
 * Why the alignment rule: invalidating a line that the buffer shares with another variable
 * throws away that variable's latest value, and cleaning it can write stale data over the
 * buffer.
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

#define DCACHE_LINE 32u

/* Provided by the platform (the checks simulate them). */
void dcache_clean(uint32_t addr, size_t len);
void dcache_invalidate(uint32_t addr, size_t len);
void dma_hw_tx(uint32_t addr, size_t len);
void dma_hw_rx(uint32_t addr, size_t len);

/* ===================== YOUR CODE ===================== */

bool dma_buf_ok(uint32_t addr, size_t len) {
    /* TODO */
    (void)addr;
    return len > 0u;
}

int dma_send(uint32_t addr, size_t len) {
    /* TODO: cache maintenance */
    dma_hw_tx(addr, len);
    return 0;
}

int dma_recv_start(uint32_t addr, size_t len) {
    /* TODO: cache maintenance */
    dma_hw_rx(addr, len);
    return 0;
}

void dma_recv_done(uint32_t addr, size_t len) {
    /* TODO */
    (void)addr;
    (void)len;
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

/* ---- simulated memory system: 4 KiB RAM, 1 KiB direct-mapped write-back cache ---- */
#define RAM_BASE 0x20000000u
#define RAM_SIZE 4096u
#define CACHE_LINES 32u /* 32 x 32 bytes = 1 KiB */

static uint8_t g_ram[RAM_SIZE];
static struct {
    bool valid, dirty;
    uint32_t line_addr;
    uint8_t data[DCACHE_LINE];
} g_line[CACHE_LINES];
static unsigned g_maintenance_calls, g_dma_calls;

static uint32_t ram_index(uint32_t addr) { return addr - RAM_BASE; }

static void write_back(unsigned i) {
    if (g_line[i].valid && g_line[i].dirty) {
        memcpy(&g_ram[ram_index(g_line[i].line_addr)], g_line[i].data, DCACHE_LINE);
        g_line[i].dirty = false;
    }
}

static unsigned fill(uint32_t addr) {
    const uint32_t la = addr & ~(DCACHE_LINE - 1u);
    const unsigned i = (la / DCACHE_LINE) % CACHE_LINES;
    if (!g_line[i].valid || g_line[i].line_addr != la) {
        write_back(i); /* eviction of a dirty line writes it to RAM */
        g_line[i].valid = true;
        g_line[i].dirty = false;
        g_line[i].line_addr = la;
        memcpy(g_line[i].data, &g_ram[ram_index(la)], DCACHE_LINE);
    }
    return i;
}

static uint8_t cpu_read(uint32_t addr) { return g_line[fill(addr)].data[addr % DCACHE_LINE]; }

static void cpu_write(uint32_t addr, uint8_t v) {
    const unsigned i = fill(addr);
    g_line[i].data[addr % DCACHE_LINE] = v;
    g_line[i].dirty = true;
}

static void for_each_line(uint32_t addr, size_t len, bool clean, bool invalidate) {
    g_maintenance_calls++;
    if (len == 0u) {
        return;
    }
    const uint32_t first = addr & ~(DCACHE_LINE - 1u);
    for (uint32_t la = first; la < addr + len; la += DCACHE_LINE) {
        const unsigned i = (la / DCACHE_LINE) % CACHE_LINES;
        if (g_line[i].valid && g_line[i].line_addr == la) {
            if (clean) {
                write_back(i);
            }
            if (invalidate) {
                g_line[i].valid = false;
            }
        }
    }
}

void dcache_clean(uint32_t addr, size_t len) { for_each_line(addr, len, true, false); }
void dcache_invalidate(uint32_t addr, size_t len) { for_each_line(addr, len, false, true); }

static uint8_t g_wire[256];
static size_t g_wire_len;
void dma_hw_tx(uint32_t addr, size_t len) {
    g_dma_calls++;
    memcpy(g_wire, &g_ram[ram_index(addr)], len); /* DMA reads RAM, not the cache */
    g_wire_len = len;
}

static uint32_t g_rx_addr;
static size_t g_rx_len;
void dma_hw_rx(uint32_t addr, size_t len) {
    g_dma_calls++;
    g_rx_addr = addr;
    g_rx_len = len;
}
static void dma_engine_writes(uint8_t seed) { /* the transfer happens, straight into RAM */
    for (size_t k = 0; k < g_rx_len; k++) {
        g_ram[ram_index(g_rx_addr) + k] = (uint8_t)(seed + k);
    }
}

static void reset_memory(void) {
    memset(g_ram, 0xEE, sizeof g_ram);
    memset(g_line, 0, sizeof g_line);
    g_maintenance_calls = g_dma_calls = 0;
    g_wire_len = 0;
}

#define BUF 0x20000100u

static void test_buffer_rules(void) {
    check(dma_buf_ok(BUF, 64), __LINE__);
    check(!dma_buf_ok(BUF + 4u, 64), __LINE__);
    check(!dma_buf_ok(BUF, 60), __LINE__);
    check(!dma_buf_ok(BUF, 0), __LINE__);
}

static void test_transmit_sends_what_the_cpu_wrote(void) {
    reset_memory();
    for (uint32_t k = 0; k < 64; k++) {
        cpu_write(BUF + k, (uint8_t)('A' + k % 26)); /* sits in dirty lines, not yet in RAM */
    }
    if (!check_eq((uintmax_t)dma_send(BUF, 64), 0, __LINE__)) return;
    if (!check_eq((uintmax_t)g_wire_len, 64u, __LINE__)) return;
    for (uint32_t k = 0; k < 64; k++) {
        if (!check_eq((uintmax_t)g_wire[k], (uintmax_t)((uint8_t)('A' + k % 26)), __LINE__)) return;
    }
}

static void test_receive_survives_evictions_and_stray_reads(void) {
    reset_memory();
    for (uint32_t k = 0; k < 64; k++) {
        cpu_write(BUF + k, 0x11); /* old contents, dirty in the cache */
    }
    if (!check_eq((uintmax_t)dma_recv_start(BUF, 64), 0, __LINE__)) return;
    (void)cpu_read(BUF + 40u); /* a stray or speculative read during the transfer... */
    dma_engine_writes(0x40);
    (void)cpu_read(BUF + 1024u); /* ...and other work evicts one of the buffer's lines */
    dma_recv_done(BUF, 64);
    for (uint32_t k = 0; k < 64; k++) {
        if (!check_eq((uintmax_t)cpu_read(BUF + k), (uintmax_t)((uint8_t)(0x40 + k)),
                      __LINE__)) return;
    }
}

static void test_bad_buffers_are_refused_untouched(void) {
    reset_memory();
    check_eq((uintmax_t)dma_send(BUF + 8u, 64), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)dma_recv_start(BUF, 50), (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)g_maintenance_calls, 0u, __LINE__);
    check_eq((uintmax_t)g_dma_calls, 0u, __LINE__);
}

int main(void) {
    run("buffer rules", test_buffer_rules);
    run("transmit sends what the cpu wrote", test_transmit_sends_what_the_cpu_wrote);
    run("receive survives evictions and stray reads",
        test_receive_survives_evictions_and_stray_reads);
    run("bad buffers are refused untouched", test_bad_buffers_are_refused_untouched);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Transmit needs one operation before the DMA starts. Receive needs one before and one after.
 *
 * 2. Before receiving, invalidate rather than clean: the buffer's old contents are about to be
 *    replaced, and a clean would only waste time writing them back. Some code uses
 *    clean-and-invalidate here, which is also correct for aligned buffers.
 */
