/*
 * fences_message_passing.c - publishing data to another thread with release and acquire
 *
 * Three kinds of "barrier", from weakest to strongest:
 *
 *   compiler barrier   __asm__ volatile("" ::: "memory") or atomic_signal_fence:
 *                      stops the COMPILER moving memory accesses across it; emits
 *                      nothing. Enough between an ISR and the code it interrupts on
 *                      a single core.
 *   C11 fence/atomics  atomic_thread_fence, release/acquire loads and stores: the
 *                      compiler emits whatever the CPU needs (dmb ish on Armv7,
 *                      nothing for acquire on x86), so other cores see a consistent
 *                      order.
 *   explicit Arm ops   DMB / DSB / ISB via CMSIS __DMB() etc.: needed where C11 has
 *                      no word for it: completion of device writes, MPU/FPU/VTOR
 *                      changes, code just written to RAM, WFI.
 *
 * This program runs the classic message-passing pattern between two threads:
 * the writer fills the data and then publishes a flag with release; the
 * reader waits for the flag with acquire and is then guaranteed to see the
 * data.
 *
 *   writer                         reader
 *   payload[0..3] = ...            while (!acquire-load(ready)) {}
 *   release-store(ready, true) --> payload[0..3] is all visible here
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g fences_message_passing.c -o fences_message_passing && ./fences_message_passing
 */
#include <threads.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define COMPILER_BARRIER() __asm__ volatile("" ::: "memory")

/* plain data, published by the flag */
static uint32_t s_payload[4];
static atomic_bool s_ready;

static int writer(void *arg) {
    (void)arg;
    for (uint32_t i = 0; i < 4; i++) {
        s_payload[i] = 0xC0DE0000u + i;
    }
    /* on Armv7: dmb ish; str */
    atomic_store_explicit(&s_ready, true, memory_order_release);
    return 0;
}

/* One round: start the writer, wait for the flag, check the payload. */
static bool one_round(void) {
    atomic_store_explicit(&s_ready, false, memory_order_relaxed);
    for (int i = 0; i < 4; i++) {
        s_payload[i] = 0;
    }
    thrd_t t;
    if (thrd_create(&t, writer, NULL) != thrd_success) {
        return false;
    }
    /* on Armv7: ldr; dmb ish */
    while (!atomic_load_explicit(&s_ready, memory_order_acquire)) {
    }
    bool ok = true;
    for (uint32_t i = 0; i < 4; i++) {
        ok = ok && s_payload[i] == 0xC0DE0000u + i;
    }
    thrd_join(t, NULL);
    return ok;
}

static int s_shared_with_isr;

int main(void) {
    printf("--- 1. Release/acquire publishes the payload ---\n");
    int good = 0;
    for (int round = 0; round < 200; round++) {
        good += one_round() ? 1 : 0;
    }
    printf("%d of 200 rounds saw the complete payload after the flag\n", good);

    printf("\n--- 2. A compiler barrier orders the compiler, and emits nothing ---\n");
    s_shared_with_isr = 1;
    /* the compiler can't move the store above below this point */
    COMPILER_BARRIER();
    /* the C11 spelling of the same thing */
    atomic_signal_fence(memory_order_seq_cst);
    printf("s_shared_with_isr = %d  (gcc -S -O2 shows no instruction for "
           "either barrier)\n",
           s_shared_with_isr);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Release/acquire publishes the payload ---
 *   200 of 200 rounds saw the complete payload after the flag
 *
 *   --- 2. A compiler barrier orders the compiler, and emits nothing ---
 *   s_shared_with_isr = 1  (gcc -S -O2 shows no instruction for either barrier)
 */
