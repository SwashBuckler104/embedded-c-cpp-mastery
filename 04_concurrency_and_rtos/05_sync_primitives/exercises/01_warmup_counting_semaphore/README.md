# 01 · Warm-up · A counting semaphore from a mutex and a condition variable

**Type:** implement · **Time:** 15 min

A semaphore is a count of permits. `wait` takes one, blocking while none are left; `post` returns
one. RTOS kernels provide it natively, and on Linux `sem_t` does. Build it yourself from the two
primitives you already know, to see that a semaphore is just a counter with a predicate loop:

```c
typedef struct { pthread_mutex_t m; pthread_cond_t available; uint32_t count; } csem_t;

int csem_init(csem_t *s, uint32_t initial);
void csem_wait(csem_t *s);      /* blocks while count == 0 */
bool csem_trywait(csem_t *s);   /* never blocks */
void csem_post(csem_t *s);
uint32_t csem_value(csem_t *s);
```

The test uses it two ways: as a resource count (at most 3 of 8 workers inside at once) and as a
signal (initial value 0, posted by another thread). Implement the TODOs in
[`exercise.c`](exercise.c).

```sh
ctest --preset tsan -L exercise -R counting_semaphore --output-on-failure
```

<details><summary>Hint 1</summary>

`csem_wait`: lock, `while (count == 0) pthread_cond_wait(...)`, decrement, unlock.
</details>
<details><summary>Hint 2</summary>

`csem_post` increments under the lock and signals once. Why `signal` and not `broadcast`? Only
one permit was added, so only one waiter can make progress.
</details>
