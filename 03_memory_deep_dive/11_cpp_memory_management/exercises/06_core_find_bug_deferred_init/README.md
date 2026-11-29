# 06 · Core · Find the bug: the deferred driver object

**Type:** find the bug · **Time:** 25 min

Some objects can't be constructed when their owner is: a driver that needs the clocks configured,
or a peripheral object whose parameters come from flash. Without the heap, the answer is storage
inside the owner and **placement new** later. `Deferred<T>` (a minimal `std::optional`) does
that:

```cpp
struct Board {
    char rev;
    Deferred<DmaChannel> dma;   // DmaChannel is alignas(16)
};
board.dma.emplace(0x2000'0000u);   // construct now, in place
board.dma->start();
board.dma.reset();                 // end its life
```

It works in the bring-up test, which only ever emplaces once into a global. In the product, the
DMA engine faults with an alignment error, and a driver that is re-initialised after a fault leaks
its interrupt registration. There are **three** bugs in
[`exercise/deferred.hpp`](exercise/deferred.hpp). Find and fix them.

```sh
ctest --preset debug -L exercise -R deferred_init --output-on-failure
```

<details><summary>Hint 1</summary>

What is `alignof(unsigned char[16])`? Where does `storage_` end up inside `Board`?
</details>
<details><summary>Hint 2</summary>

Placement new starts a lifetime. What ends it? Count the destructor calls for `emplace`, `emplace`,
`reset` and the end of the scope.
</details>
<details><summary>Hint 3</summary>

`std::construct_at` and `std::destroy_at` (C++20, `<memory>`) are the named forms of placement new
and an explicit destructor call. `std::launder` is needed to reach an object created in storage
through a pointer to the storage.
</details>
