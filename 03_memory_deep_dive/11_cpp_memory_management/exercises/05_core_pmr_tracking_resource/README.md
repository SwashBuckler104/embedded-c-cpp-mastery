# 05 · Core · Prove it doesn't touch the heap: a tracking `memory_resource`

**Type:** implement · **Time:** 35 min

`std::pmr` containers take their memory from a `std::pmr::memory_resource` chosen at run time. Two
things make that useful in firmware: a static arena behind the container, and a way to **prove**
how much a code path allocates. You write both halves.

**Part 1.** `TrackingResource` forwards to an upstream resource and records bytes in use, the
high-water mark and the number of allocations:

```cpp
class TrackingResource final : public std::pmr::memory_resource {
public:
    explicit TrackingResource(std::pmr::memory_resource* upstream) noexcept;
    std::size_t in_use() const noexcept;
    std::size_t peak() const noexcept;
    std::size_t count() const noexcept;
private:
    void* do_allocate(std::size_t bytes, std::size_t align) override;
    void do_deallocate(void* p, std::size_t bytes, std::size_t align) override;
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override;
    ...
};
```

**Part 2.** A ground station uploads a mission as text, `"n,e,d;n,e,d;..."` in centimetres (NED
frame). Parse it into a `std::pmr::vector<Waypoint>`:

```cpp
bool parse_mission(std::string_view text, std::pmr::vector<Waypoint>& out);
```

- exactly **one** allocation for a non-empty mission and none for empty text, from the resource
  `out` was built with; nothing from the default resource (the test installs a watcher there)
- each field is a decimal `int32_t`: no spaces, no empty fields, no overflow, exactly three fields
  per waypoint, no empty records (so no leading or trailing `;`)
- on malformed text: return false and leave `out` empty

Declarations are in [`api.hpp`](api.hpp); implement them in [`exercise.cpp`](exercise.cpp).

```sh
ctest --preset debug -L exercise -R pmr_tracking_resource --output-on-failure
```

<details><summary>Hint 1</summary>

`deallocate` is always called with the same size and alignment as the matching `allocate`, so
`in_use_ -= bytes` is exact.
</details>
<details><summary>Hint 2</summary>

Count the `;` characters first and `reserve(count + 1)`. A `std::string`, `std::vector` or
`std::istringstream` created inside the parser would allocate from the default resource.
`std::string_view` and `std::from_chars` (`<charconv>`) allocate nothing.
</details>
<details><summary>Hint 3</summary>

`from_chars` returns a pointer to the first character it didn't use. A field is valid when the
error code is empty and that pointer is the end of the field.
</details>
