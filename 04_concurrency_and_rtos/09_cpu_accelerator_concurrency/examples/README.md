# Examples: CPU-accelerator concurrency

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [descriptor_ring.c](descriptor_ring.c) | The CPU and a device hand job descriptors back and forth |
| [ping_pong_buffers.c](ping_pong_buffers.c) | DMA fills one half of a buffer while the CPU works on the other |
| [timeline_fence.cpp](timeline_fence.cpp) | "is job 41 done?" becomes "completed >= 41" |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g -pthread descriptor_ring.c -o descriptor_ring && ./descriptor_ring
gcc -std=c17 -Wall -Wextra -g -pthread ping_pong_buffers.c -o ping_pong_buffers && ./ping_pong_buffers
g++ -std=c++20 -Wall -Wextra -g -pthread timeline_fence.cpp -o timeline_fence && ./timeline_fence
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
