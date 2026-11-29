# 02 · Warm-up · Predict the schedule

**Type:** predict the output · **Time:** 10 min

Three periodic tasks run on a fixed-priority preemptive RTOS with **rate-monotonic** priorities
(shorter period, higher priority). All three are released together at t = 0, and each job is
released at the start of its period. A tick-driven simulator prints which task runs in each tick,
or `.` when the CPU is idle.

| Task | C (ticks) | T (ticks) | Role |
|---|---|---|---|
| L | 2 | 15 | logger |
| F | 1 | 3 | flight control |
| N | 2 | 5 | navigation |

What does it print for ticks 0 to 14? Write the 15 characters on one line in
[`answer.txt`](answer.txt). Then answer for yourself: what is L's response time, and how much
slack is left in the hyperperiod?

The simulator is in [`test.c`](test.c); don't run it until you've written your answer.

```sh
ctest --preset debug -L exercise -R predict_schedule --output-on-failure
```

<details><summary>Hint 1</summary>

Order by priority first: F (T = 3), then N (T = 5), then L (T = 15). At each tick, release any
job whose period starts, then run the highest-priority task with work left.
</details>
<details><summary>Hint 2</summary>

F runs at ticks 0, 3, 6, 9 and 12 no matter what. N's second job is released at tick 5, its third
at tick 10.
</details>
