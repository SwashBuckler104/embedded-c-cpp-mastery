/*
 * single_core_spin_model.c - why spinning on a lock is wrong on a single core
 *
 * A spinlock waits by looping "is it free yet?". That only makes sense if the lock holder
 * is running at the same time, on another core, and will release it soon. On one core,
 * while the spinner runs, the holder cannot run, so the lock cannot be released. This
 * program simulates two tasks step by step (one time unit per step, time slices of 10):
 *
 *   1 core:   H H S S S S S S S S S S H S      H holds the lock and needs 3 steps; its slice
 *                 ^ spinner burns a whole        ends after 2. S spins 10 useless steps
 *                   slice, never succeeds        before H can run again and release it.
 *   2 cores:  H H H                          H keeps running on its own core,
 *             S S S S                        S waits only for the rest of the section.
 *
 * On one core, protect short sections by masking interrupts or the scheduler, and block
 * (mutex, semaphore) for long ones.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g single_core_spin_model.c -o single_core_spin_model && ./single_core_spin_model
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t finish;     /* step at which both tasks are done */
    uint32_t spin_steps; /* CPU steps the spinner spent failing to get the lock */
} result_t;

/* Holder: owns the lock from step 0 and needs `cs` steps of work before releasing it; it has
 * `slice_left` steps left in its current slice. Spinner: needs the lock for 1 step of work.
 * `yield` makes the spinner give up the CPU after one failed attempt (sched_yield). */
static result_t simulate(uint32_t cores, uint32_t cs, uint32_t slice_left, uint32_t slice,
                         bool yield) {
    result_t r = {0, 0};
    uint32_t holder_left = cs;
    bool locked = true, spinner_done = false;
    int running = 0; /* single core: 0 = holder, 1 = spinner */
    uint32_t left_in_slice = slice_left;

    for (uint32_t step = 0; step < 1000u; step++) {
        bool holder_runs, spinner_runs;
        if (cores >= 2) {
            holder_runs = holder_left > 0;
            spinner_runs = !spinner_done;
        } else {
            holder_runs = running == 0 && holder_left > 0;
            spinner_runs = running == 1 && !spinner_done;
        }
        if (holder_runs && --holder_left == 0) {
            locked = false; /* released at the end of this step */
        }
        bool spinner_failed = false;
        if (spinner_runs) {
            if (locked || holder_runs) { /* lock still held during this step */
                r.spin_steps++;
                spinner_failed = true;
            } else {
                locked = true;
                spinner_done = true;
            }
        }
        if (holder_left == 0 && spinner_done) {
            r.finish = step + 1;
            return r;
        }
        if (cores < 2) {
            const bool cur_done = running == 0 ? holder_left == 0 : spinner_done;
            if (--left_in_slice == 0 || cur_done || (running == 1 && yield && spinner_failed)) {
                running ^= 1;
                left_in_slice = slice;
            }
        }
    }
    return r;
}

int main(void) {
    /* Holder needs 3 steps in the lock and has 2 steps left in its slice; slices are 10. */
    printf("--- 1. One core, spinning: the spinner burns its whole slice ---\n");
    const result_t spin1 = simulate(1, 3, 2, 10, false);
    printf("spin steps = %u, finished at step %u  (a 3-step section cost %u steps)\n",
           spin1.spin_steps, spin1.finish, spin1.finish);

    printf("\n--- 2. One core, yield after a failed try: one wasted step ---\n");
    const result_t spin2 = simulate(1, 3, 2, 10, true);
    printf("spin steps = %u, finished at step %u  (close to blocking on a mutex)\n",
           spin2.spin_steps, spin2.finish);

    printf("\n--- 3. Two cores, spinning: waits only while the holder works ---\n");
    const result_t spin3 = simulate(2, 3, 2, 10, false);
    printf("spin steps = %u, finished at step %u  (the holder ran in parallel)\n",
           spin3.spin_steps, spin3.finish);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. One core, spinning: the spinner burns its whole slice ---
 *   spin steps = 10, finished at step 14  (a 3-step section cost 14 steps)
 *
 *   --- 2. One core, yield after a failed try: one wasted step ---
 *   spin steps = 1, finished at step 5  (close to blocking on a mutex)
 *
 *   --- 3. Two cores, spinning: waits only while the holder works ---
 *   spin steps = 3, finished at step 4  (the holder ran in parallel)
 */
