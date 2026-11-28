# 05 · Core · Transfers without deadlock: lock ordering

**Type:** implement · **Time:** 20 min

Each account has its own mutex. A transfer must hold **both** accounts' mutexes while it moves
money, so no observer ever sees money missing or duplicated. Two threads transferring in
opposite directions (A→B and B→A) at the same time each take their first lock and wait forever
for the other's: the textbook deadlock.

```c
#define NUM_ACCOUNTS 8
typedef struct { pthread_mutex_t lock; int64_t balance; } account_t;
extern account_t g_accounts[NUM_ACCOUNTS];

void accounts_init(int64_t initial_each);
/* Move amount from -> to. false (no change) if from has insufficient funds.
 * from == to is a valid no-op that returns true. */
bool transfer(size_t from, size_t to, int64_t amount);
int64_t total_balance(void);   /* locks all accounts in order, sums */
```

## Constraints
- No global lock: transfers between unrelated accounts must proceed in parallel.
- Deadlock-free for any mix of concurrent transfers. TSan's deadlock detector must report no
  lock-order inversion (run with `--preset tsan`).
- `from == to` must not lock the same mutex twice (a default mutex would self-deadlock).

<details><summary>Hint 1</summary>

Deadlock needs a cycle in the wait-for graph. Make cycles impossible by always acquiring locks
in one global order.
</details>
<details><summary>Hint 2</summary>

Lock `min(from, to)` first, then `max(from, to)`. The direction of the money flow doesn't
matter to the locks.
</details>
<details><summary>Hint 3</summary>

The test has a watchdog. If the workers don't finish within a few seconds, it reports a
deadlock and exits instead of hanging.
</details>

## Follow-ups
- The four Coffman conditions for deadlock. Which one does lock ordering break?
- `pthread_mutex_trylock` with back-off: how does it avoid deadlock, and what new problem
  (livelock) can it cause?
- In C++, `std::scoped_lock(a, b)` does this for you. How?
