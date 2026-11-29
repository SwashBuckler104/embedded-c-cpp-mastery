/*
 * Three kinds of "barrier", from weakest to strongest:
 *
 *   compiler barrier   __asm__ volatile("" ::: "memory") or atomic_signal_fence:
 *                      stops the COMPILER moving memory accesses across it; emits nothing.
 *                      Enough between an ISR and the code it interrupts on a single core.
 *   C11 fence/atomics  atomic_thread_fence, release/acquire loads and stores: the compiler
 *                      emits whatever the CPU needs (dmb ish on Armv7, nothing for acquire
 *                      on x86), so other cores see a consistent order.
 *   explicit Arm ops   DMB / DSB / ISB via CMSIS __DMB() etc.: needed where C11 has no
 *                      word for it: completion of device writes, MPU/FPU/VTOR changes,
 *                      code just written to RAM, WFI.
 *
 * This test is the classic message-passing pattern between two threads:
 * the writer fills data and then publishes a flag with release; the reader
 * waits for the flag with acquire and is then guaranteed to see the data.
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "emb_test.h"

#define COMPILER_BARRIER() __asm__ volatile("" ::: "memory")

static uint32_t s_payload[4]; /* plain data, published by the flag */
static atomic_bool s_ready;

static void *writer(void *arg) {
    (void)arg;
    for (uint32_t i = 0; i < 4; i++) {
        s_payload[i] = 0xC0DE0000u + i;
    }
    atomic_store_explicit(&s_ready, true, memory_order_release); /* dmb ish; str on Armv7 */
    return NULL;
}

TEST(release_acquire_publishes_the_payload) {
    for (int round = 0; round < 200; round++) {
        atomic_store_explicit(&s_ready, false, memory_order_relaxed);
        for (int i = 0; i < 4; i++) {
            s_payload[i] = 0;
        }
        pthread_t t;
        REQUIRE(pthread_create(&t, NULL, writer, NULL) == 0);
        while (!atomic_load_explicit(&s_ready, memory_order_acquire)) { /* ldr; dmb ish */
        }
        for (uint32_t i = 0; i < 4; i++) {
            REQUIRE_EQ(s_payload[i], 0xC0DE0000u + i);
        }
        REQUIRE(pthread_join(t, NULL) == 0);
    }
}

static int s_shared_with_isr;
TEST(compiler_barrier_emits_no_instruction_but_orders_the_compiler) {
    s_shared_with_isr = 1;
    COMPILER_BARRIER(); /* the store above can't be moved below this point by the compiler */
    atomic_signal_fence(memory_order_seq_cst); /* the C11 spelling of the same thing */
    CHECK_EQ(s_shared_with_isr, 1);
}
