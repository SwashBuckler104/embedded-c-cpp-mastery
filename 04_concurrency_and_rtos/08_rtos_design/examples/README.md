# Examples: RTOS design

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [deferred_interrupt.c](deferred_interrupt.c) | The ISR does the minimum, a task does the rest |
| [fixed_priority_simulator.c](fixed_priority_simulator.c) | A fixed-priority scheduler, simulated one tick at a time |
| [rta_blocking_jitter.c](rta_blocking_jitter.c) | response-time analysis with blocking, jitter and short deadlines |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g -pthread deferred_interrupt.c -o deferred_interrupt && ./deferred_interrupt
gcc -std=c17 -Wall -Wextra -g fixed_priority_simulator.c -o fixed_priority_simulator && ./fixed_priority_simulator
gcc -std=c17 -Wall -Wextra -g rta_blocking_jitter.c -o rta_blocking_jitter && ./rta_blocking_jitter
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
