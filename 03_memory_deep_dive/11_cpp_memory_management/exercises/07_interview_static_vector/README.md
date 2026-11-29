# 07 · Interview · Write a `StaticVector<T, N>`

**Type:** implement (whiteboard) · **Time:** 40 min

A favourite embedded C++ question: "we can't use the heap; write a vector with a fixed capacity".
It tests whether you know the difference between **storage** and **objects**. `std::array<T, N>`
won't do: it constructs all N elements up front, and needs `T` to be default-constructible.

```cpp
template <typename T, std::size_t N>
class StaticVector {
public:
    ~StaticVector();                               // destroys the live elements
    template <typename... Args>
    T* emplace_back(Args&&... args);               // nullptr when full, nothing constructed
    bool push_back(const T& v);
    void pop_back() noexcept;                      // precondition: !empty()
    void clear() noexcept;                         // destroys in reverse order
    std::size_t size() const noexcept;
    T& operator[](std::size_t i) noexcept;
    T* begin() noexcept;  T* end() noexcept;
private:
    /* raw storage for N objects of type T */
    std::size_t size_ = 0;
};
```

Complete [`exercise/static_vector.hpp`](exercise/static_vector.hpp). The test uses a type with no
default constructor, 8-byte alignment and counted constructors and destructors.

```sh
ctest --preset debug -L exercise -R static_vector --output-on-failure
```

**Follow-ups an interviewer may ask:**
1. Why `alignas(T) std::byte storage_[N * sizeof(T)]` and not `T storage_[N]`?
2. When do you need `std::launder`?
3. What should copy construction do, if you add it? And move?
4. How would you make `emplace_back` exception-safe if `T`'s constructor could throw?

<details><summary>Hint 1</summary>

`std::construct_at(p, args...)` starts a lifetime in raw storage; `std::destroy_at(p)` ends it.
Increment `size_` only after construction.
</details>
<details><summary>Hint 2</summary>

The address of slot `i` is `storage_ + i * sizeof(T)`, reinterpreted as `T*`. To access the object
living there through that pointer, pass it through `std::launder`.
</details>
<details><summary>Answers to the follow-ups</summary>

1. `T storage_[N]` would construct N objects up front (and require a default constructor). Raw
   bytes hold no objects until you create them; `alignas(T)` gives the bytes T's alignment.
2. When you reach an object created by placement new through a pointer that was derived from the
   storage rather than from the value placement new returned. In practice: always, for a pointer
   computed from `storage_`. (C++20 relaxed this for some cases, through implicit object
   creation, but launder keeps the code correct under C++17 too.)
3. Copy: construct each live element of the source into this vector's slots (`construct_at(raw(i),
   other[i])`), never `memcpy` unless `T` is trivially copyable. Move: move-construct each element
   and leave the source's elements in their moved-from state (still alive, still counted).
4. Construct first, increment `size_` after: if the constructor throws, `size_` is unchanged and
   the invariant holds. For copy construction of the whole container, destroy the elements already
   copied before letting the exception propagate.
</details>
