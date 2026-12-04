# Core interview topics

The questions that come up most often in embedded C/C++ technical interviews: memory, pointers,
bits, undefined behaviour, concurrency and RTOS. Each entry gives a short answer you should be
able to say out loud, then links to the lesson section and to the interview-level exercises that
prove you can write the code from a blank file.

**How to use this page:** cover the answer, say yours out loud (about 60 seconds), check, then
do the linked interview exercise with autocomplete off. Then run the
[mock interview](mock_interview.md) end to end.

## C foundations

### 1. Arrays, pointers, `sizeof` and pointer arithmetic
In most expressions an array decays to a pointer to its first element, which loses its length.
The exceptions are `sizeof`, unary `&` and string-literal initialisers. A parameter declared
`T a[N]` is really `T *a`, so `sizeof` gives the pointer size and the length must be passed
separately. `p + n` advances `n * sizeof *p` bytes, and `q - p` counts elements. A pointer may
point one past the end of an array but must not be dereferenced there. Forming anything further
out, or comparing pointers into different objects with `<`, is undefined.
- Lesson: [01/03 Pointers and arrays](../../01_c_foundations/03_pointers_and_arrays/lesson.md)
- Exercises: [lower_bound with pointers](../../01_c_foundations/03_pointers_and_arrays/exercises/07_interview_lower_bound/exercise.c),
  [predict pointer arithmetic](../../01_c_foundations/03_pointers_and_arrays/exercises/08_interview_predict_pointer_arithmetic/exercise.c),
  [payload copy find-the-bug](../../01_c_foundations/03_pointers_and_arrays/exercises/06_core_find_bug_payload_copy/exercise.c)

### 2. `const`, `volatile`, and reading declarations
Read right to left from the name. `const int *p` is a pointer to const data, `int *const p` is a
const pointer, and `const volatile uint32_t *const REG` is a fixed pointer to a read-only
hardware register whose every read must happen. `volatile` forces each access to be performed,
in order relative to other volatile accesses. It gives no atomicity, no ordering of other
accesses, and no barrier. `const` objects can live in flash. Casting `const` away and writing is
UB if the object itself is const.
- Lesson: [01/05 const, volatile, declarations](../../01_c_foundations/05_const_volatile_declarations/lesson.md)
- Exercises: [UART driver from a register map](../../01_c_foundations/05_const_volatile_declarations/exercises/06_interview_uart_register_driver/exercise.c),
  [declaration quiz](../../01_c_foundations/05_const_volatile_declarations/exercises/07_interview_declaration_quiz/exercise.c)

### 3. The meanings of `static`
At file scope, on a variable or function, `static` gives **internal linkage**: the name is
private to its translation unit. At block scope it gives **static storage duration**: the
variable lives for the whole program in `.data`/`.bss`, is initialised once before `main` (in C),
and keeps its value between calls, which makes the function non-reentrant. C++ adds static class
members, which belong to the class rather than to each object. Headers declare with `extern`, and
exactly one `.c` defines. A `static` variable in a header gives every file its own copy.
- Lesson: [01/08 static, extern, linkage](../../01_c_foundations/08_static_extern_linkage/lesson.md)
- Exercises: [lazy table init](../../01_c_foundations/08_static_extern_linkage/exercises/06_interview_lazy_crc_table/exercise.c),
  [linkage quiz](../../01_c_foundations/08_static_extern_linkage/exercises/07_interview_linkage_quiz/exercise.c),
  [static in a header find-the-bug](../../01_c_foundations/08_static_extern_linkage/exercises/04_core_find_bug_static_in_header/exercise/main.c)

### 4. Undefined behaviour
UB means the standard imposes no requirements, and the optimiser assumes it never happens. That
can delete checks such as `x + 1 < x`, or move effects to other places. The common cases are
signed overflow, out-of-bounds access, use after free, null dereference, shifting by at least
the type's width, unsequenced modification, strict-aliasing violations, misaligned access,
uninitialised reads and data races. Tools: UBSan (operations), ASan (memory), TSan (races),
MSan/Valgrind (uninitialised reads), and compiler warnings (sequence points). Unsigned
wrap-around is defined. Converting an out-of-range value to a signed type is
implementation-defined.
- Lesson: [01/10 Undefined behaviour](../../01_c_foundations/10_undefined_behaviour/lesson.md)
- Exercises: [robust atoi](../../01_c_foundations/10_undefined_behaviour/exercises/07_interview_parse_i32/exercise.c),
  [defined/impl-defined/unspecified/undefined quiz](../../01_c_foundations/10_undefined_behaviour/exercises/06_interview_ub_classification_quiz/exercise.c)

## Embedded C

### 5. Bit manipulation
Set `r |= 1u << n`, clear `r &= ~(1u << n)`, toggle `^=`, test `(r >> n) & 1u`. Always work on
unsigned types: `1 << 31` is UB with a signed `int`. Fields use `(r & ~mask) | ((v << off) & mask)`,
with a mask built as `0xFFFFFFFFu >> (32 - width)` so that a width of 32 has no UB. Classic
tricks: `x & (x - 1)` clears the lowest set bit (so it tests powers of two), `x & -x` (unsigned)
isolates it, `(x + a - 1) & ~(a - 1)` aligns up, popcount by Kernighan's loop or SWAR, and bit
reversal by swapping halves of halves. The XOR swap breaks when both operands are the same
object.
- Lesson: [02/01 Bit manipulation](../../02_embedded_c/01_bit_manipulation/lesson.md)
- Exercises: [bit-trick round](../../02_embedded_c/01_bit_manipulation/exercises/08_interview_bit_tricks_bundle/exercise.c),
  [bit fields across byte boundaries](../../02_embedded_c/01_bit_manipulation/exercises/09_interview_bitstream_reader/exercise.c),
  [align up/down](../../02_embedded_c/01_bit_manipulation/exercises/03_core_align_up_down/exercise.c)

### 6. Endianness and serialisation
Little-endian stores the least significant byte at the lowest address (x86, Cortex-M).
Big-endian is network order. Detect it through a `uint8_t *` view or `memcpy`, not a pointer
cast. Serialise portably with shifts on bytes (`(uint32_t)p[0] << 24 | ...`), which works on
any host and at any alignment. Never `memcpy` or `write` a struct to a wire: padding, byte order
and alignment all differ between ends. `htonl` needs no `#ifdef`: build the big-endian bytes and
`memcpy` them into a `uint32_t`.
- Lesson: [02/02 Endianness and serialisation](../../02_embedded_c/02_endianness_and_serialisation/lesson.md)
- Exercises: [htonl without #ifdef](../../02_embedded_c/02_endianness_and_serialisation/exercises/06_interview_portable_htonl/exercise.c),
  [CAN Intel/Motorola signals](../../02_embedded_c/02_endianness_and_serialisation/exercises/08_interview_can_signal_decode/exercise.c),
  [union byte views](../../02_embedded_c/02_endianness_and_serialisation/exercises/07_interview_predict_union_bytes/exercise.c)

## Memory

### 7. Storage layout: `.text`, `.rodata`, `.data`, `.bss`, stack, heap
Code and `const` data live in flash. Initialised globals (`.data`) occupy RAM *and* flash (the
initial image, which the reset handler copies). Zero-initialised globals (`.bss`) occupy only
RAM and are zeroed at reset. Locals are on the stack (grows down), and `malloc` uses the heap
(grows up, usually avoided). At reset the core loads SP and PC from the vector table, then
software copies `.data`, zeroes `.bss`, sets up clocks and the FPU, runs constructors, and calls
`main`. Detect stack overflow with painting, a canary, an MPU guard or `PSPLIM`.
- Lesson: [03/01 Storage layout](../../03_memory_deep_dive/01_storage_layout/lesson.md) (annotated
  [linker script](../../03_memory_deep_dive/01_storage_layout/arm/cortex_m4.ld) and
  [startup code](../../03_memory_deep_dive/01_storage_layout/arm/startup_cm4.c))
- Exercises: [crash record that survives reset](../../03_memory_deep_dive/01_storage_layout/exercises/06_interview_noinit_crash_record/exercise.c),
  [reset handler init](../../03_memory_deep_dive/01_storage_layout/exercises/02_core_reset_handler_init/exercise.c),
  [section quiz](../../03_memory_deep_dive/01_storage_layout/exercises/01_warmup_section_quiz/exercise.c)

### 8. Alignment and padding
Each type must sit at a multiple of its alignment. Structs insert padding so members, and array
elements, stay aligned. A struct's alignment is its largest member's, and its size rounds up to
that. Order members largest-first to shrink them. Misaligned access is UB, faults on Cortex-M0,
and costs extra cycles elsewhere. Read unaligned data with `memcpy` or byte shifts. Packed
structs remove padding, but member access gets slower and `&member` can be a misaligned pointer.
DMA and cache buffers need `_Alignas(line)` and line-sized lengths.
- Lesson: [03/03 Alignment and padding](../../03_memory_deep_dive/03_alignment_and_padding/lesson.md)
- Exercises: [aligned_malloc/aligned_free](../../03_memory_deep_dive/03_alignment_and_padding/exercises/06_interview_aligned_malloc/exercise.c),
  [layout predictions](../../03_memory_deep_dive/03_alignment_and_padding/exercises/07_interview_predict_layout_hard/exercise.c),
  [DMA alignment find-the-bug](../../03_memory_deep_dive/03_alignment_and_padding/exercises/04_core_find_bug_dma_alignment/exercise.c)

### 9. `malloc`/`free` internals
Each block carries a header (size plus an allocated bit, stored in the low bits because sizes are
multiples of 8). `free(p)` reads it at `p - header`. Free blocks form an implicit list (walk
everything), an explicit list (linked through their payloads), or segregated lists by size
class. Placement is first fit or best fit. Split large blocks, and coalesce neighbours on free
using boundary tags (footers) to look backwards in O(1). Internal fragmentation is waste inside
blocks. External fragmentation is free memory in pieces too small to use.
- Lesson: [03/06 malloc internals](../../03_memory_deep_dive/06_malloc_internals/lesson.md)
- Exercises: the allocator series, ending with
  [realloc](../../03_memory_deep_dive/06_malloc_internals/exercises/07_interview_realloc/exercise.c) and an
  [explicit free list](../../03_memory_deep_dive/06_malloc_internals/exercises/08_interview_explicit_free_list/exercise.c)

### 10. Why embedded avoids the heap; memory pools
A general heap has non-deterministic timing, fragmentation that grows over uptime, failure modes
that are hard to test, and it isn't ISR-safe, which is why MISRA bans it. Alternatives: static
allocation (the linker), an init-time heap then frozen, arenas (bump, reset all), stack
allocators (LIFO markers), fixed-block pools (a free list threaded through free blocks, O(1),
no external fragmentation), and slabs (one pool per size class). Pools shared with ISRs need a
short critical section that saves and restores the interrupt mask.
- Lesson: [03/07 Pools and arenas](../../03_memory_deep_dive/07_pools_and_arenas/lesson.md)
- Exercises: [ISR-safe pool](../../03_memory_deep_dive/07_pools_and_arenas/exercises/07_interview_isr_safe_pool/exercise.c),
  [C++ object pool](../../03_memory_deep_dive/07_pools_and_arenas/exercises/06_interview_cpp_object_pool/exercise.cpp),
  [fixed-block pool](../../03_memory_deep_dive/07_pools_and_arenas/exercises/03_core_fixed_block_pool/exercise.c)

### 11. `memcpy` vs `memmove`
`memcpy` requires non-overlapping regions (its parameters are `restrict`), so it can copy in any
order. `memmove` handles overlap by choosing a direction: forward when `dst < src`, backward when
`dst` lies inside `(src, src + n)`. Fast versions copy words: a byte prologue to align, aligned
words, then a byte tail. That only works when both pointers share the same misalignment, uses a
`may_alias` type to stay within the aliasing rules, and must never touch bytes outside the
ranges. `strncpy` doesn't guarantee a terminator. Use `snprintf` or `strlcpy`.
- Lesson: [03/04 memcpy and memmove](../../03_memory_deep_dive/04_memcpy_memmove/lesson.md)
- Exercises: [word-at-a-time memmove](../../03_memory_deep_dive/04_memcpy_memmove/exercises/07_interview_word_memmove/exercise.c),
  [strncpy find-the-bug](../../03_memory_deep_dive/04_memcpy_memmove/exercises/08_interview_find_bug_strncpy/exercise.c),
  [memmove](../../03_memory_deep_dive/04_memcpy_memmove/exercises/03_core_memmove/exercise.c)

### 12. Strict aliasing and type punning
An object may only be accessed through its own type (qualified, or the signed/unsigned variant),
an aggregate containing it, or a character type. The optimiser assumes differently typed
pointers don't alias, and can return stale values at `-O2`. Pun with `memcpy` (C and C++), a union
(C only, UB in C++), or `std::bit_cast` (C++20). `char *` may read anything, but a `uint8_t[]`
buffer may not be read as `uint32_t`. `-fno-strict-aliasing` is a compiler-specific escape hatch.
- Lesson: [03/05 Strict aliasing](../../03_memory_deep_dive/05_strict_aliasing_and_type_punning/lesson.md)
- Exercises: [implement bit_cast (C++)](../../03_memory_deep_dive/05_strict_aliasing_and_type_punning/exercises/06_interview_cpp_bit_cast/exercise.cpp),
  [Internet checksum find-the-bug](../../03_memory_deep_dive/05_strict_aliasing_and_type_punning/exercises/04_core_find_bug_internet_checksum/exercise.c)

## Concurrency and RTOS

### 13. `volatile` is not atomic
`volatile` only guarantees that each access is performed. `count++` is still a load, an add and
a store, so an ISR or another thread between them loses updates (the demo here loses about 40%).
Fixes: C11 atomics (`atomic_fetch_add`, `atomic_exchange`), a short critical section (save
PRIMASK, mask, restore), hardware set/clear registers for shared peripheral registers (BSRR), and
the hi-lo-hi re-read for 64-bit counters on 32-bit cores. `volatile` is right for MMIO, signal
handler flags (`volatile sig_atomic_t`), and single aligned word reads of ISR-written values.
- Lesson: [04/02 volatile is not atomic](../../04_concurrency_and_rtos/02_volatile_is_not_atomic/lesson.md)
- Exercises: [GPIO read-modify-write race](../../04_concurrency_and_rtos/02_volatile_is_not_atomic/exercises/06_interview_find_bug_gpio_rmw_race/exercise.c),
  [64-bit timer read](../../04_concurrency_and_rtos/02_volatile_is_not_atomic/exercises/04_core_read_64bit_timer/exercise.c),
  [volatile quiz](../../04_concurrency_and_rtos/02_volatile_is_not_atomic/exercises/02_warmup_volatile_quiz/exercise.c)

### 14. Threads, mutexes, condition variables, deadlock
A data race (unsynchronised conflicting accesses) is UB. Mutexes create happens-before between an
unlock and the next lock. Condition variables wait for a predicate under a mutex, always in a
`while` loop (spurious and stolen wakeups). Deadlock needs mutual exclusion, hold-and-wait, no
preemption and circular wait. Prevent it with a global lock order or `std::scoped_lock`, and never
call callbacks while holding a lock. Lazy initialisation: `pthread_once`, or a C++ function-local
`static`.
- Lesson: [04/01 Threads, mutexes, condvars](../../04_concurrency_and_rtos/01_threads_mutexes_condvars/lesson.md)
- Exercises: [C++ blocking queue](../../04_concurrency_and_rtos/01_threads_mutexes_condvars/exercises/07_interview_cpp_blocking_queue/exercise.cpp),
  [thread-safe singleton](../../04_concurrency_and_rtos/01_threads_mutexes_condvars/exercises/06_interview_cpp_thread_safe_singleton/exercise.cpp),
  [lock ordering](../../04_concurrency_and_rtos/01_threads_mutexes_condvars/exercises/05_core_bank_transfer_lock_order/exercise.c)

### 15. Atomics and the memory model
Relaxed operations are atomic but unordered. A release store paired with an acquire load that
reads it makes everything before the store visible after the load: that's the pattern for
publishing data. `seq_cst` adds one total order, which forbids the store-buffering outcome
(r1 == r2 == 0). CAS loops implement arbitrary read-modify-writes, and suffer from ABA unless a
tag or LL/SC is used. Atomics aren't lock-free on Cortex-M0. Lock-free means someone always
progresses, and wait-free means everyone does.
- Lesson: [04/03 Atomics and the memory model](../../04_concurrency_and_rtos/03_atomics_and_memory_model/lesson.md)
- Exercises: [lock-free stack and ABA](../../04_concurrency_and_rtos/03_atomics_and_memory_model/exercises/07_interview_lock_free_stack_aba/exercise.c),
  [memory-order quiz](../../04_concurrency_and_rtos/03_atomics_and_memory_model/exercises/06_interview_memory_order_quiz/exercise.c),
  [seqlock](../../04_concurrency_and_rtos/03_atomics_and_memory_model/exercises/04_core_seqlock/exercise.c)

### 16. Lock-free SPSC queues (ISR to task)
Each index has one writer: the producer owns `head` and the consumer owns `tail`. With
free-running indices and a power-of-two capacity, `head - tail` is the fill level and full is
distinct from empty. The producer reads `tail` with acquire, writes the slot, then publishes
`head` with release, and the consumer mirrors that. It's wait-free with no masking, and the
indices go on separate cache lines on multicore. For latest-value semantics use a triple buffer.
For DMA, expose contiguous regions.
- Lesson: [04/04 Lock-free queues](../../04_concurrency_and_rtos/04_lock_free_queues/lesson.md)
- Exercises: [SPSC ordering find-the-bug](../../04_concurrency_and_rtos/04_lock_free_queues/exercises/06_interview_find_bug_spsc_ordering/exercise.c),
  [triple buffer](../../04_concurrency_and_rtos/04_lock_free_queues/exercises/07_interview_triple_buffer/exercise.c),
  [SPSC queue in C11](../../04_concurrency_and_rtos/04_lock_free_queues/exercises/03_core_spsc_queue_c11/exercise.c)

### 17. FreeRTOS scheduling
The highest-priority Ready task always runs. Equal priorities time-slice each tick. A task that
never blocks starves lower priorities. `vTaskDelay` is relative (and drifts), while
`xTaskDelayUntil` is absolute (an exact grid, and returns `pdFALSE` on a missed deadline). Create
tasks statically, give stack depth in words, and size it by measurement (high-water mark). Check
schedulability with rate-monotonic priorities and response-time analysis,
`R = C + Σ ⌈R/Tⱼ⌉Cⱼ`.
- Lesson: [04/06 FreeRTOS tasks and scheduling](../../04_concurrency_and_rtos/06_freertos_tasks_and_scheduling/lesson.md)
- Exercises: [rate-monotonic analysis](../../04_concurrency_and_rtos/06_freertos_tasks_and_scheduling/exercises/06_interview_rate_monotonic_analysis/exercise.c),
  [predict a preemption trace](../../04_concurrency_and_rtos/06_freertos_tasks_and_scheduling/exercises/05_core_predict_preemption_order/exercise.c),
  [periodic task with miss detection](../../04_concurrency_and_rtos/06_freertos_tasks_and_scheduling/exercises/03_core_periodic_task/exercise.c)

### 18. FreeRTOS synchronisation, priority inversion, ISRs
Queues copy data and block with timeouts. Binary semaphores signal (and saturate). Mutexes have
an owner and **priority inheritance**, which bounds priority inversion: here 51 ticks became 17.
Never take a mutex in an ISR. ISRs use only `FromISR` APIs and `portYIELD_FROM_ISR`, defer work to
a task (notifications are fastest), drop and count when queues are full, and must sit at or below
`configMAX_SYSCALL_INTERRUPT_PRIORITY` (numerically at or above) if they call the kernel. Event
groups wait on any or all conditions.
- Lesson: [04/07 FreeRTOS sync and IPC](../../04_concurrency_and_rtos/07_freertos_sync_and_ipc/lesson.md)
- Exercises: [ISR-to-task pipeline](../../04_concurrency_and_rtos/07_freertos_sync_and_ipc/exercises/07_interview_isr_to_task_pipeline/exercise.c),
  [event-group start-up](../../04_concurrency_and_rtos/07_freertos_sync_and_ipc/exercises/06_interview_event_group_startup/exercise.c),
  [priority inversion find-the-bug](../../04_concurrency_and_rtos/07_freertos_sync_and_ipc/exercises/04_core_find_bug_priority_inversion/exercise.c)

## Running all interview-level exercises

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
ctest --preset asan-ubsan -L exercise -R interview          # C topics, memory, bits
cmake --preset tsan && cmake --build --preset tsan
ctest --preset tsan -L exercise -R interview                # concurrency
cmake --preset freertos && cmake --build --preset freertos
ctest --preset freertos -L exercise -R 'freertos.*interview'
```
