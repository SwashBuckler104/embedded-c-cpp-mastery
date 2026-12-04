# Examples: lock-free queues

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [false_sharing.cpp](false_sharing.cpp) | Two threads, two separate counters, and still they slow each other down |
| [spsc_queue_template.cpp](spsc_queue_template.cpp) | The single-producer single-consumer ring as a C++ template |
| [spsc_ring.c](spsc_ring.c) | The lock-free ring buffer every ISR-to-task channel is built on |

## Build and run

```sh
g++ -std=c++20 -Wall -Wextra -g -pthread false_sharing.cpp -o false_sharing && ./false_sharing
g++ -std=c++20 -Wall -Wextra -g -pthread spsc_queue_template.cpp -o spsc_queue_template && ./spsc_queue_template
gcc -std=c17 -Wall -Wextra -g -pthread spsc_ring.c -o spsc_ring && ./spsc_ring
```

Files that end with an "Expected output" comment show what they print on a 64-bit Linux PC.
`false_sharing.cpp` has none, because the output changes between compilers or between runs.
On a 32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can
differ.
