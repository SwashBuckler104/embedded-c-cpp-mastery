/*
 * Why a spinlock is wrong on a single core: a step-by-step model of two tasks
 * sharing CPUs, one time unit per step.
 *
 *   1 core, round-robin slices of 10:
 *   time ─► |H H|S S S S S S S S S S|H|S  done
 *            ^ holder takes the lock 2 units before its slice ends
 *                ^ spinner gets the CPU and spins its whole slice: the lock can't
 *                  be released while the holder isn't running
 *
 *   2 cores: H H H        (holder keeps running on its own core)
 *            S S S S      (spinner waits only for the rest of the section)
 *
 * On one core, protect short sections by masking interrupts or the scheduler,
 * and block (mutex, semaphore) for long ones. Spinning pays off only when the
 * holder is running on another core at the same time.
 */
#include <stdbool.h>
#include <stdint.h>

#include "emb_test.h"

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

TEST(one_core_spinning_burns_a_whole_slice) {
    const result_t r = simulate(1, 3, 2, 10, false);
    CHECK_EQ(r.spin_steps, 10u); /* the entire slice, with zero chance of success */
    CHECK_EQ(r.finish, 14u);     /* 2 + 10 + 1 + 1: a 3-step section cost 14 steps */
}

TEST(one_core_yielding_wastes_one_step_per_attempt) {
    const result_t r = simulate(1, 3, 2, 10, true);
    CHECK_EQ(r.spin_steps, 1u);
    CHECK_EQ(r.finish, 5u); /* close to blocking on a mutex */
}

TEST(two_cores_spinning_overlaps_the_holders_work) {
    const result_t r = simulate(2, 3, 2, 10, false);
    CHECK_EQ(r.spin_steps, 3u); /* waits while the holder finishes on the other core */
    CHECK_EQ(r.finish, 4u);
}
