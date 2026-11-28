# 06 · Interview · Implement `bit_cast` in C++ (pre-C++20)

**Type:** implement (C++) · **Time:** 20-30 min

In C++, union punning is undefined, and `reinterpret_cast<uint32_t&>(f)` violates the aliasing
rules. C++20 added `std::bit_cast`. Toolchains stuck on C++17, which includes many embedded
ones, need their own. Implement it in [`exercise/bit_cast.hpp`](exercise/bit_cast.hpp):

```cpp
template <class To, class From>
To my_bit_cast(const From& src) noexcept;
```

## Requirements
- Compile-time errors (a `static_assert` or a constraint) when `sizeof(To) != sizeof(From)`, or
  when either type isn't trivially copyable.
- `To` must be default-constructible for the simple version (state that as a requirement).
- Define it with `std::memcpy`, which compilers turn into a register move.

<details><summary>Hint 1</summary>

`static_assert(sizeof(To) == sizeof(From));` and
`static_assert(std::is_trivially_copyable_v<To> && std::is_trivially_copyable_v<From>);`.
</details>
<details><summary>Hint 2</summary>

`To dst; std::memcpy(&dst, &src, sizeof(To)); return dst;`
</details>
<details><summary>Hint 3</summary>

Why can't this version be `constexpr`? (`memcpy` isn't usable in constant expressions.
`std::bit_cast` is constexpr because it's built on the compiler intrinsic
`__builtin_bit_cast`.)
</details>

## Follow-ups
- Why is `reinterpret_cast<const uint32_t&>(f)` undefined, but `reinterpret_cast<const unsigned char*>(&f)` fine?
- How would you lift the default-constructible requirement? (Use `std::aligned_storage` or a
  raw byte buffer plus placement or implicit-lifetime rules, or just use C++20.)
