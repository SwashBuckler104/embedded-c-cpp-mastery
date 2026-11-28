# 06 · Interview · A thread-safe singleton in C++

**Type:** implement (C++) · **Time:** 15-20 min

"Write a thread-safe singleton" is a classic, and the follow-ups are what count. Implement
`Logger::instance()` so that exactly one `Logger` is ever constructed, even when many threads
call it for the first time simultaneously, and make `log()` thread-safe.

```cpp
class Logger {
public:
    static Logger& instance();
    void log(int value);          // thread-safe: append to an internal fixed-size ring
    int  count() const;           // number of log() calls so far
    static int constructions();   // how many Logger objects were ever created
};
```

## Constraints
- No heap allocation in `instance()`.
- Builds with `-fno-exceptions -fno-rtti`, and must be TSan-clean.

<details><summary>Hint 1</summary>

Since C++11, initialising a function-local `static` is guaranteed to happen exactly once, even
under concurrency. The compiler emits a guard variable and a lock (`__cxa_guard_acquire`).
</details>
<details><summary>Hint 2</summary>

`static Logger& instance() { static Logger s; return s; }`. That's the "Meyers singleton".
</details>
<details><summary>Hint 3</summary>

`log()` mutates shared state, so protect it with a `std::mutex` member (`mutable` if `count()`
locks it too).
</details>

## Follow-ups
- Many embedded toolchains build with `-fno-threadsafe-statics` to save code and avoid needing
  an RTOS mutex in the runtime. What breaks, and what do you do instead? (Construct singletons
  explicitly during single-threaded init, before the scheduler starts.)
- Why are singletons often discouraged? (Hidden global state, hard to test, unclear
  initialisation order across translation units. Prefer dependency injection, see
  `09_system_architecture`.)
- The C equivalent: `pthread_once` / C11 `call_once`.
