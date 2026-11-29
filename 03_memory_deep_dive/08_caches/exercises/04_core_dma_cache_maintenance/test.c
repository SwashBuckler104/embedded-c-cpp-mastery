#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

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

TEST(buffer_rules) {
    CHECK(dma_buf_ok(BUF, 64));
    CHECK(!dma_buf_ok(BUF + 4u, 64));
    CHECK(!dma_buf_ok(BUF, 60));
    CHECK(!dma_buf_ok(BUF, 0));
}

TEST(transmit_sends_what_the_cpu_wrote) {
    reset_memory();
    for (uint32_t k = 0; k < 64; k++) {
        cpu_write(BUF + k, (uint8_t)('A' + k % 26)); /* sits in dirty lines, not yet in RAM */
    }
    REQUIRE_EQ(dma_send(BUF, 64), 0);
    REQUIRE_EQ(g_wire_len, 64u);
    for (uint32_t k = 0; k < 64; k++) {
        REQUIRE_EQ(g_wire[k], (uint8_t)('A' + k % 26));
    }
}

TEST(receive_survives_evictions_and_stray_reads) {
    reset_memory();
    for (uint32_t k = 0; k < 64; k++) {
        cpu_write(BUF + k, 0x11); /* old contents, dirty in the cache */
    }
    REQUIRE_EQ(dma_recv_start(BUF, 64), 0);
    (void)cpu_read(BUF + 40u); /* a stray or speculative read during the transfer... */
    dma_engine_writes(0x40);
    (void)cpu_read(BUF + 1024u); /* ...and other work evicts one of the buffer's lines */
    dma_recv_done(BUF, 64);
    for (uint32_t k = 0; k < 64; k++) {
        REQUIRE_EQ(cpu_read(BUF + k), (uint8_t)(0x40 + k));
    }
}

TEST(bad_buffers_are_refused_untouched) {
    reset_memory();
    CHECK_EQ(dma_send(BUF + 8u, 64), -1);
    CHECK_EQ(dma_recv_start(BUF, 50), -1);
    CHECK_EQ(g_maintenance_calls, 0u);
    CHECK_EQ(g_dma_calls, 0u);
}
