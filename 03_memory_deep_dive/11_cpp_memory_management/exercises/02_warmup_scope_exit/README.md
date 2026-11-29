# 02 · Warm-up · A scope guard for cleanup without exceptions

**Type:** implement · **Time:** 20 min

Initialisation sequences in firmware have many steps, and each failure must undo the steps
before it. Without exceptions, the usual C answer is a ladder of `goto cleanup_n` labels. In C++, a
**scope guard** runs a callable when the scope ends, unless the code reaches the point where the
work should be kept and dismisses it:

```cpp
bool radio_start() {
    if (!power_on()) return false;
    auto off = make_scope_exit([] { power_off(); });
    if (!load_firmware()) return false;      // power_off() runs
    off.dismiss();                            // success: keep the power on
    return true;
}
```

Implement in [`exercise/scope_exit.hpp`](exercise/scope_exit.hpp):

```cpp
template <typename F> class ScopeExit {
public:
    explicit ScopeExit(F f);
    ~ScopeExit();                    // calls f once, unless dismissed
    ScopeExit(ScopeExit&& other);    // takes over the duty; other no longer calls anything
    ScopeExit(const ScopeExit&) = delete;
    ScopeExit& operator=(const ScopeExit&) = delete;
    ScopeExit& operator=(ScopeExit&&) = delete;
    void dismiss() noexcept;
};

template <typename F> ScopeExit<F> make_scope_exit(F f);
```

```sh
ctest --preset debug -L exercise -R scope_exit --output-on-failure
```

<details><summary>Hint 1</summary>

Two members: the callable and a `bool active_`. The destructor calls the callable if `active_`.
</details>
<details><summary>Hint 2</summary>

The move constructor must set `other.active_ = false`, or both objects run the cleanup: the
same class of bug as a double free.
</details>
