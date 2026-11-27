# From Java Streams to C++ Algorithms

## Translation table

| Java Stream | Classic `<algorithm>` | C++20 ranges |
|-------------|----------------------|--------------|
| `Arrays.stream(a)` | `a.begin(), a.end()` | `a` |
| `IntStream.range(0, n)` | — | `std::views::iota(0, n)` |
| `Stream.iterate(seed, f).limit(n)` | loop | `views::iota(0, n) \| views::transform(...)` |
| `.filter(p)` | `std::copy_if` | `views::filter(p)` |
| `.map(f)` | `std::transform` | `views::transform(f)` |
| `.flatMap(...)` | nested loop | `views::join` |
| `.limit(n)` / `.skip(n)` | iterator arithmetic | `views::take(n)` / `views::drop(n)` |
| `.sorted(cmp)` | `std::sort(b, e, cmp)` | `std::ranges::sort(r, cmp, proj)` |
| `.distinct()` | `sort` + `std::unique` | same |
| `.reduce(0, +)` / `.sum()` | `std::accumulate` | loop over view / C++23 `fold_left` |
| `.count()` with filter | `std::count_if` | `std::ranges::count_if` |
| `.anyMatch / allMatch / noneMatch` | `std::any_of / all_of / none_of` | `std::ranges::` versions |
| `.min / .max` | `std::min_element / max_element / minmax_element` | `std::ranges::` versions |
| `.findFirst()` | `std::find_if` | `std::ranges::find_if` |
| `Collectors.toList()` | output iterator into an `std::array` | `std::ranges::copy(view, out.begin())` |
| `Collectors.groupingBy(k, counting())` | `std::array<count, K>` indexed by key | same |
| `Collectors.partitioningBy(p)` | `std::partition` / `std::stable_partition` (in place) | `std::ranges::partition` |

## Key differences

- **No hidden allocation.** A Java `collect(toList())` creates an `ArrayList`. In C++ you
  supply the destination, so you also decide what happens when it's full.
- **Views are lazy and non-owning.** A view over a temporary that has died is a dangling
  reference. Keep the underlying array alive while you use the view.
- **Algorithms can run at compile time.** Most of `<algorithm>` is `constexpr` since C++20,
  so a report over constant data (like `kCounts` in `_3`) costs nothing at runtime.
- **Iterators are pointers on arrays.** On `std::array`, `begin()` is just a pointer, and the
  optimiser turns `std::accumulate` into the same loop you'd write by hand.

## Embedded tip: integer maths

Many MCUs have no FPU (Cortex-M0/M3). Keep sensor data in fixed units — deci-degrees,
millivolts, milli-g — and divide only when displaying. The examples here do exactly that.
