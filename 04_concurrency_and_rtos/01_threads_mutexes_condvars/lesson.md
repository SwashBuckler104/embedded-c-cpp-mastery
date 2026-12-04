# Threads, mutexes and condition variables

## 1. Why it matters

Robotics software is concurrent everywhere: sensor drivers, estimators, planners and logging
run as separate threads on a Jetson or Linux SBC, and as RTOS tasks on the MCU underneath.
Race conditions and deadlocks there don't fail tests. They fail at 2 a.m. on a robot in the
field. Interviewers probe this hard: what a race is, how a mutex fixes it, why condition
variables need a loop, and how deadlock is prevented.

## 2. Mental model

A **thread** is an independent flow of control with its own stack and registers, sharing the
process's memory with every other thread. The scheduler can switch threads between *any* two
instructions, and on a multicore they truly run at the same time.

```
 counter++ compiles to three steps:          two threads, one interleaving:
   load  r0, [counter]                       T1: load r0 = 5
   add   r0, r0, 1                           T2: load r0 = 5
   store [counter], r0                       T1: add, store 6
                                             T2: add, store 6     <- one increment lost
```

A **data race** is two accesses to the same memory location, from different threads, at least
one a write, with no happens-before relation between them. In C11 and C++11 it's **undefined
behaviour**. That's not "you might lose an increment": the compiler may assume it never happens
(caching, tearing, reordering).

Tools that create **happens-before**:

```
 mutex:   T1: lock ... write x ... unlock ----> T2: lock ... read x ... unlock
                         (unlock synchronises-with the next lock of the same mutex)
 join:    T1 writes x, exits ------------------> main: thrd_join(T1, NULL); read x
 condvar: always used WITH a mutex; it adds "sleep until signalled" on top
 atomics: release store ----------------------> acquire load  (next topics)
```

**Deadlock** needs four conditions at once (Coffman): mutual exclusion, hold-and-wait, no
preemption, and circular wait. Break any one and deadlock is impossible. In practice, break
circular wait with a **global lock order**.

## 3. Core concepts

### 3.1 Creating and joining
Standard C (C11) has threads in `<threads.h>`. A thread runs a function `int f(void *arg)`:

```c
thrd_t t;
thrd_create(&t, sum_slice, &work[0]);     /* start: f runs with arg = &work[0] */
...
int result;
thrd_join(t, &result);                    /* wait for it to finish; get its return value */
```

[examples/thread_basics.c](examples/thread_basics.c): give each thread its own struct and
combine the results after `thrd_join`. That needs no lock, because join synchronises: all the
thread's writes are visible after join returns. C++ has the same model in `std::thread`
([examples/std_thread_basics.cpp](examples/std_thread_basics.cpp)).

The C11 mutex and condition variable types, `mtx_t` and `cnd_t`, have no static initialiser.
Set them up with `mtx_init(&m, mtx_plain)` and `cnd_init(&cv)` before any thread uses them,
and destroy them at the end.

### 3.2 Mutexes: critical sections
Lock, touch shared state, unlock. Keep the section short, never block (I/O, sleep) inside it,
and protect *invariants*, not variables: `count` and `total` that must agree are read in one
critical section (exercise 02). In C++, use RAII locks (`std::lock_guard`, `std::unique_lock`)
so every return path unlocks ([examples/std_thread_basics.cpp](examples/std_thread_basics.cpp)).

### 3.3 Condition variables: waiting for a state
[examples/condvar_handoff.c](examples/condvar_handoff.c):

```c
mtx_lock(&m);
while (!ready) {                   /* WHILE: spurious wakeups, stolen wakeups */
    cnd_wait(&cv, &m);             /* atomically: unlock, sleep, relock on wake */
}
use(shared_state);
mtx_unlock(&m);
```

The *predicate* (`ready`, `count > 0`) is shared state guarded by the mutex. The condition
variable is only the doorbell. Use `cnd_broadcast` when several waiters may need to re-check
(for example on shutdown), and `cnd_signal` when exactly one can proceed.

### 3.4 Deadlock and how to prevent it
[examples/demo_ub_lock_order_inversion.cpp](examples/demo_ub_lock_order_inversion.cpp):
ThreadSanitizer (TSan) reports `lock-order-inversion (potential deadlock)` from a run that
didn't deadlock, because it records the lock-order graph. The demo is C++ because TSan does
not work with C11 `<threads.h>` on GCC 11 and Clang 14. Prevention:
- one global lock order (by address, index or level), as in exercise 05
- acquire all locks at once with a deadlock-avoiding primitive (`std::scoped_lock`)
- never call unknown code (callbacks) while holding a lock
- `trylock` with back-off. This avoids deadlock but can **livelock**: everyone backs off forever.

**Starvation**: a thread never gets the lock because others always win it, as with unfair locks
or priority scheduling. **Priority inversion**, its real-time cousin, is in
`07_freertos_sync_and_ipc`.

### 3.5 Races beyond "missing lock"
- **Check-then-act**: the check and the action must be one critical section (exercise 04).
- **Lazy initialisation**: use C11 `call_once`, C++ `std::call_once` or a C++ function-local
  `static` (exercise 06).
- **Publishing a pointer** to a half-initialised object to another thread: needs release and
  acquire ordering (`03_atomics_and_memory_model`).

### 3.6 Embedded angles
- On an MCU without an OS there are no threads, but ISRs preempt the main loop with the same
  hazards (`02_volatile_is_not_atomic`).
- RTOS mutexes add priority inheritance. Standard C11 mutexes have no such option. On
  embedded Linux it is a POSIX mutex attribute (the priority-inherit protocol), and real-time
  robot control threads should use it.
- Never take a mutex in an ISR. Blocking is impossible there.

## 4. Pitfalls and UB

| Mistake | Consequence | Caught by |
|---|---|---|
| Unprotected shared read-modify-write | lost updates, torn values, UB | TSan `data race` ([demo](examples/demo_ub_data_race.cpp)) |
| `if` instead of `while` around `cond_wait` | proceeds on a spurious or stolen wakeup | review, rare test failures |
| Signal without changing the predicate under the lock | lost wakeup, so a waiter sleeps forever | review |
| Inconsistent lock order | deadlock under load | TSan `lock-order-inversion` |
| Re-locking a non-recursive mutex | self-deadlock | TSan, review |
| Holding a lock while calling a callback | deadlock or long latency | review |
| Reading two related fields under two separate lock/unlock pairs | inconsistent snapshot | tests, review |

## 5. MISRA / CERT lens

- **MISRA C:2023** added concurrency guidance for C11 threads. Objects shared between threads
  need synchronisation, and thread and mutex objects must be used correctly (no use of a
  destroyed mutex, consistent locking). MISRA C:2012 treated concurrency as outside its scope.
- **CERT C, CON rules.** Avoid race conditions when using library functions. Wrap condition
  waits in a loop. Prevent deadlock with a consistent lock order. Don't destroy a mutex while it
  is locked. Join or detach threads.
- **CERT C++, CON rules.** Use RAII locks. Don't speculatively lock a non-recursive mutex the
  thread already owns.

## 6. Interview questions

1. **[CORE]** What is a race condition? What is a data race? Are they the same?
   <details><summary>Answer</summary>

   A race condition is any bug where the outcome depends on timing (including check-then-act
   with proper locks around each half). A data race is specifically two unsynchronised accesses
   to the same location, at least one a write. That's UB in C/C++. Every data race is a race
   condition, but not every race condition is a data race.
   </details>
2. **[CORE]** Why must `cnd_wait` (or `std::condition_variable::wait`) be called in a loop?
   <details><summary>Answer</summary>

   Spurious wakeups are permitted, and another thread may consume the state between the signal
   and this thread reacquiring the mutex. Re-check the predicate after every wakeup.
   </details>
3. **[CORE]** What are the conditions for deadlock, and how do you prevent it?
   <details><summary>Answer</summary>

   Mutual exclusion, hold-and-wait, no preemption, circular wait. Prevent it with a global lock
   order (breaks circular wait), acquiring all locks at once (`std::scoped_lock`), timeouts or
   trylock with back-off, and not calling external code while holding locks.
   </details>
4. **[CORE]** Mutex vs binary semaphore?
   <details><summary>Answer</summary>

   A mutex has an owner: only the locker may unlock, it can support priority inheritance and
   recursion, and it exists for mutual exclusion. A semaphore has no owner, any context can
   give it, and it exists for signalling or counting (an ISR can give a semaphore). Using a
   binary semaphore as a lock loses priority inheritance (see `07_freertos_sync_and_ipc`).
   </details>
5. Livelock vs starvation vs deadlock?
   <details><summary>Answer</summary>

   Deadlock: everyone is blocked waiting on each other. Livelock: everyone is running (retrying
   or backing off) but nobody progresses. Starvation: some thread never gets the resource while
   others do.
   </details>
6. **[CORE]** How do you make a lazy singleton thread-safe in C and in C++?
   <details><summary>Answer</summary>

   C: C11 `call_once`, or initialise before starting threads. C++11: a function-local
   `static` is initialised exactly once, thread-safely. Embedded builds with
   `-fno-threadsafe-statics` lose that guarantee, so initialise during single-threaded start-up.
   </details>
7. Why is holding a lock while calling a user callback dangerous?
   <details><summary>Answer</summary>

   The callback may try to take the same lock (self-deadlock), take other locks in the opposite
   order (deadlock), or block for a long time (latency for everyone waiting).
   </details>

## 7. Exercises

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | implement | [Parallel maximum with threads](exercises/01_warmup_parallel_max/exercise.c) |
| 02 | warm-up | implement | [A mutex-protected statistics counter](exercises/02_warmup_locked_counter/exercise.c) |
| 03 | core | implement | [Bounded blocking queue with condvars](exercises/03_core_bounded_blocking_queue/exercise.c) |
| 04 | core | find the bug | [Check-then-act](exercises/04_core_find_bug_check_then_act/exercise.c) |
| 05 | core | implement | [Transfers without deadlock](exercises/05_core_bank_transfer_lock_order/exercise.c) |
| 06 | interview | implement (C++) | [Thread-safe singleton](exercises/06_interview_cpp_thread_safe_singleton/exercise.cpp) |
| 07 | interview | implement (C++) | [Generic blocking queue](exercises/07_interview_cpp_blocking_queue/exercise.cpp) |

How to build, run and check them: [exercises/README.md](exercises/README.md).

## 8. Further reading

- Anthony Williams, *C++ Concurrency in Action*, 2nd ed. (Manning): Chapter 2 "Managing
  threads", Chapter 3 "Sharing data between threads", Chapter 4 "Synchronizing concurrent
  operations".
- Paul E. McKenney, *Is Parallel Programming Hard, And, If So, What Can You Do About It?*
  (free): the chapters on locking.
- Bryant & O'Hallaron, *Computer Systems: A Programmer's Perspective*, 3rd ed., Chapter 12
  "Concurrent Programming".
- SEI CERT C Coding Standard, CON rules (free online).
