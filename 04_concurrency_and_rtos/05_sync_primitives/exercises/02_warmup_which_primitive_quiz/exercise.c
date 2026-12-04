/*
 * Exercise 02 - warm-up (10 min) - Quiz: which primitive?
 *
 * For each situation, pick the best primitive.
 *
 * A mutex · B counting semaphore · C binary semaphore (signalling) · D latch · E barrier · F
 * read-write lock · G spinlock · H disable interrupts briefly
 *
 *   #   Situation
 *   1   Four DMA channels are shared by any number of driver threads; a thread needs any one
 *       free channel.
 *   2   A UART receive ISR must wake the protocol task when a complete frame has arrived.
 *   3   Two tasks append to the same log buffer; each append takes a few microseconds.
 *   4   Main starts eight worker threads and must not start the experiment until all of them
 *       have finished initialising. Initialisation happens once.
 *   5   Four threads each process a quarter of every camera frame; none may start frame n+1
 *       until all have finished frame n.
 *   6   A calibration table is read by every control loop at 1 kHz and rewritten by a parameter
 *       service a few times per minute.
 *   7   Two cores of a multicore DSP update a shared mailbox structure; each update is a
 *       handful of instructions.
 *   8   On a single-core Cortex-M4, the main loop and a timer ISR share a 64-bit timestamp.
 *   9   A task must be the only one using an I2C bus for a multi-byte transaction, and the RTOS
 *       should apply priority inheritance if a higher-priority task waits for it.
 *   10  On a single-core MCU, a task protects a 10-instruction critical section from other
 *       tasks with a spinlock. What should it use instead?
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
 *
 *   Fill in the answers[] array below, then build and run. Each answer prints
 *   PASS or FAIL. solution.c has the answers with explanations.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR ANSWERS ===================== */

static const char *const answers[] = {
    "?", /*  1: Four DMA channels are shared by any number of driver threads; a thread needs
            any one free channel. */
    "?", /*  2: A UART receive ISR must wake the protocol task when a complete frame has
            arrived. */
    "?", /*  3: Two tasks append to the same log buffer; each append takes a few
            microseconds. */
    "?", /*  4: Main starts eight worker threads and must not start the experiment until all
            of them have finished initialising. Initialisation happens once. */
    "?", /*  5: Four threads each process a quarter of every camera frame; none may start
            frame n+1 until all have finished frame n. */
    "?", /*  6: A calibration table is read by every control loop at 1 kHz and rewritten by a
            parameter service a few times per minute. */
    "?", /*  7: Two cores of a multicore DSP update a shared mailbox structure; each update
            is a handful of instructions. */
    "?", /*  8: On a single-core Cortex-M4, the main loop and a timer ISR share a 64-bit
            timestamp. */
    "?", /*  9: A task must be the only one using an I2C bus for a multi-byte transaction,
            and the RTOS should apply priority inheritance if a higher-priority task waits
            for it. */
    "?", /* 10: On a single-core MCU, a task protects a 10-instruction critical section from
            other tasks with a spinlock. What should it use instead? */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0xE70C2DE5u,
    0xE60C2C52u,
    0xE40C292Cu,
    0xE10C2473u,
    0xE00C22E0u,
    0xE30C2799u,
    0xE20C2606u,
    0xED0C3757u,
    0xE40C292Cu,
    0xED0C3757u,
};

static int failures = 0;

/* Answers are compared by hash (FNV-1a of the lower-cased, trimmed text),
 * so this file does not give them away. */
static uint32_t answer_hash(const char *s) {
    uint32_t h = 2166136261u;
    int pending_space = 0;
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    for (; *s != '\0'; s++) {
        if (*s == ' ' || *s == '\t') {
            pending_space = 1;
            continue;
        }
        if (pending_space) {
            h = (h ^ (uint32_t)' ') * 16777619u;
            pending_space = 0;
        }
        h = (h ^ (uint32_t)(unsigned char)tolower((unsigned char)*s)) * 16777619u;
    }
    return h;
}

static void check_answers(void) {
    const size_t n = sizeof answers / sizeof answers[0];
    for (size_t i = 0; i < n; i++) {
        const int ok = answer_hash(answers[i]) == answer_hashes[i];
        printf("%s  answer %zu: \"%s\"\n", ok ? "PASS" : "FAIL", i + 1, answers[i]);
        if (!ok) {
            failures++;
        }
    }
}

static void test_which_primitive_quiz(void) { check_answers(); }

int main(void) {
    test_which_primitive_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Semaphores count or signal; a mutex has an owner (which is what makes priority inheritance
 *    possible).
 *
 * 2. A latch counts down once; a barrier resets itself for the next phase.
 *
 * 3. A spinlock only makes sense if the holder is running on another core while you spin.
 */
