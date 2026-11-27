// 09_concurrency / _5_cooperative_scheduler
// Java equivalent: executorService/_1ExecuteDemo.java .. _3FixedThreadPool.java,
//                  ScheduledExecutorService
//
// Many small devices have no RTOS. Instead: a "superloop" with a time-triggered
// cooperative scheduler. A timer ISR increments a tick counter; the loop runs
// each task when its period elapses. Tasks must be short and never block —
// they're like Runnables submitted to a single-thread executor.
//
// This file needs no threads: we advance the tick ourselves, which also makes
// it 100% deterministic and testable.

#include <array>
#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

class Scheduler {
public:
    using TaskFn = void (*)(void* ctx);

    struct Task {
        TaskFn fn = nullptr;
        void* ctx = nullptr;
        uint32_t period = 0;     // ticks; 0 = one-shot
        uint32_t next_run = 0;
        bool active = false;
    };

    // Java: executor.scheduleAtFixedRate(...)
    bool add(TaskFn fn, void* ctx, uint32_t period, uint32_t first_delay = 0) {
        for (auto& t : tasks_) {
            if (!t.active) {
                t = Task{fn, ctx, period, now_ + first_delay, true};
                return true;
            }
        }
        return false;  // no free slot — fixed size, no heap
    }

    // Called from the SysTick ISR every 1 ms on real hardware.
    void tick() { ++now_; }

    // Called from main()'s while(1).
    void run_pending() {
        for (auto& t : tasks_) {
            // >>> SOLUTION: if active and due (wrap-safe compare: int32_t(now_ - next_run) >= 0), run it,
            //               then reschedule (next_run += period) or deactivate one-shots
            if (t.active && static_cast<int32_t>(now_ - t.next_run) >= 0) {
                t.fn(t.ctx);
                if (t.period == 0) {
                    t.active = false;
                } else {
                    t.next_run += t.period;   // fixed rate: no drift
                }
            }
            // <<< SOLUTION
        }
    }

    uint32_t now() const { return now_; }
    void set_now(uint32_t t) { now_ = t; }   // for testing wrap-around

private:
    std::array<Task, 8> tasks_{};
    uint32_t now_ = 0;
};

struct Counters {
    uint32_t blink = 0;
    uint32_t sensor = 0;
    uint32_t once = 0;
};

void blink_task(void* ctx) { ++static_cast<Counters*>(ctx)->blink; }
void sensor_task(void* ctx) { ++static_cast<Counters*>(ctx)->sensor; }
void boot_message(void* ctx) {
    ++static_cast<Counters*>(ctx)->once;
    std::printf("boot complete\n");
}

int main() {
    Scheduler sched;
    Counters c;
    EMB_CHECK(sched.add(blink_task, &c, 500));         // every 500 ms
    EMB_CHECK(sched.add(sensor_task, &c, 100, 10));    // every 100 ms, first at 10 ms
    EMB_CHECK(sched.add(boot_message, &c, 0, 50));     // once, at 50 ms

    // Simulate 1 second: ISR ticks, main loop polls.
    for (int ms = 0; ms < 1000; ++ms) {
        sched.run_pending();
        sched.tick();
    }
    std::printf("after 1s: blink=%u sensor=%u once=%u\n", static_cast<unsigned>(c.blink),
                static_cast<unsigned>(c.sensor), static_cast<unsigned>(c.once));
    EMB_CHECK(c.blink == 2);      // t=0, t=500
    EMB_CHECK(c.sensor == 10);    // t=10,110,...,910
    EMB_CHECK(c.once == 1);

    // The tick counter WILL wrap after 49.7 days at 1 kHz. Test it.
    Scheduler wrap;
    Counters w;
    wrap.set_now(0xFFFF'FFF0U);
    wrap.add(sensor_task, &w, 10);
    for (int i = 0; i < 40; ++i) {
        wrap.run_pending();
        wrap.tick();
    }
    EMB_CHECK(w.sensor == 4);      // keeps running across the 0xFFFFFFFF -> 0 boundary

    return emb::report("09_concurrency/_5_cooperative_scheduler");
}
