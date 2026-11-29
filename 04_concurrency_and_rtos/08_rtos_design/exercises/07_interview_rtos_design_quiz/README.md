# 07 · Interview · Quiz: real-time design

**Type:** quiz · **Time:** 15 min

Answer `true` or `false`. Write `<n> <answer>` per line in [`answer.txt`](answer.txt).

| # | Statement |
|---|---|
| 1 | A task set with total utilisation 0.9 can never be scheduled with rate-monotonic priorities. |
| 2 | Under rate-monotonic priorities, a task set whose periods are all harmonic (each divides the next) is schedulable whenever U ≤ 1. |
| 3 | The worst-case response time of a task under fixed priorities occurs when it's released together with all higher-priority tasks (the critical instant), assuming no release offsets. |
| 4 | When deadlines are shorter than periods, rate-monotonic priority assignment is optimal among fixed-priority schemes. |
| 5 | Under the priority ceiling protocol, a task can be blocked by at most one lower-priority critical section per job. |
| 6 | Priority inheritance prevents deadlock caused by two tasks locking two mutexes in opposite orders. |
| 7 | An ISR's execution time should be included in the response-time analysis of every task it can preempt. |
| 8 | Release jitter of a high-priority task can increase the worst-case response time of lower-priority tasks. |
| 9 | Raising a task's priority always reduces the worst-case response time of every task in the system. |
| 10 | Moving work from an ISR into a high-priority task can lower worst-case interrupt latency for other interrupts. |
| 11 | EDF can schedule any set of independent periodic tasks with implicit deadlines and U ≤ 1 on one core. |
| 12 | Output jitter of a control task (variation in when its output is written) can be reduced by writing outputs at a fixed point, for example at the start of the next period. |

<details><summary>Hint 1</summary>

The Liu & Layland bound is sufficient, not necessary. Harmonic periods are the best case.
</details>
<details><summary>Hint 2</summary>

Deadlock from opposite lock orders has nothing to do with priorities: no protocol that only
changes priorities can resolve a cycle of waiting tasks, except one that prevents the cycle from
forming in the first place.
</details>
<details><summary>Hint 3</summary>

Priorities are a zero-sum game: what one task gains in response time, the tasks it now preempts
lose.
</details>
