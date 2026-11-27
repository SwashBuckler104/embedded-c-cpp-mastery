# 06 — Algorithms & Ranges (the Streams equivalent)

Java Streams become `<algorithm>`, `<numeric>` and C++20 ranges. The pipelines look
similar, but nothing allocates: results go into arrays you provide, and views compute lazily.

> Java origin: `06_streams` (_1CreateStream, _2StreamTest, _3FlatMapTest, _4TestCollectors)

## Action Plan
- [x] filter / map / reduce / anyMatch / count / minmax / distinct with `<algorithm>` (`src/_1_filter_map_reduce.cpp`)
- [x] C++20 ranges: `views::filter | transform | take`, `iota`, `reverse`, `join` (flatMap), projections (`src/_2_ranges_and_views.cpp`)
- [x] groupingBy / counting / partitioningBy with enum-indexed arrays, ADC histogram, all at compile time (`src/_3_grouping_and_histograms.cpp`)
- [ ] `std::ranges::fold_left` and other C++23 additions
- [ ] Parallel algorithms — and why they don't apply on a single-core MCU
- [ ] Signal-processing algorithms: moving average, exponential filter, debouncing
- [ ] Measuring algorithm cost with the DWT cycle counter on Cortex-M

## Notes
- [`notes/_1_streams_to_algorithms.md`](notes/_1_streams_to_algorithms.md)

## Structure
- `notes/` — reference notes
- `worksheet/` — practice copies with `// TODO:` markers
- `src/` — reference solutions
