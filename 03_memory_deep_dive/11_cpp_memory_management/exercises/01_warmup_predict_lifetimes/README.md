# 01 · Warm-up · Predict the output: when do objects live and die?

**Type:** predict the output · **Time:** 10 min

RAII is only as good as your knowledge of when destructors run. What does `run()` print? Write one
line per printed token in [`answer.txt`](answer.txt).

```cpp
struct Noisy {
    char name;
    explicit Noisy(char n) : name(n) { std::printf("+%c\n", name); }
    Noisy(Noisy&& o) noexcept : name(o.name) { o.name = 'x'; std::printf("m%c\n", name); }
    ~Noisy() { std::printf("-%c\n", name); }
};

static Noisy make(char c) { return Noisy(c); }

static void run() {
    Noisy a('a');
    {
        Noisy b('b');
        Noisy c('c');
    }
    Noisy('t');
    Noisy d = make('d');
    Noisy e = std::move(a);
}
```

```sh
ctest --preset debug -L exercise -R predict_lifetimes --output-on-failure
```

<details><summary>Hint 1</summary>

Locals are destroyed at the end of their scope in reverse order of construction. A temporary
that isn't bound to anything dies at the end of its full expression (the `;`).
</details>
<details><summary>Hint 2</summary>

Since C++17, returning a prvalue (`return Noisy(c);`) and initialising from one is guaranteed
copy elision: the object is constructed directly in `d`, with no move. `std::move(a)` only casts;
the move constructor runs, and `a` survives in its moved-from state until the end of `run()`.
</details>
