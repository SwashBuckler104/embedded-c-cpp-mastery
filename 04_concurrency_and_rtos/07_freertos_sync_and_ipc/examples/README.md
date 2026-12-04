# Examples: FreeRTOS queues, semaphores, mutexes and notifications

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [deferred_interrupt.c](deferred_interrupt.c) | A short ISR hands the work to a task with a task notification |
| [priority_inversion.c](priority_inversion.c) | A high-priority task stuck behind a medium one, and the mutex fix |
| [queue_producer_consumer.c](queue_producer_consumer.c) | A FreeRTOS queue carries messages between tasks, by value |

## Build and run

These programs run on the FreeRTOS kernel. Build it once with `tools/fetch_freertos.sh`
from the repository root (see [../../freertos/README.md](../../freertos/README.md)).

```sh
gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include deferred_interrupt.c ../../freertos/build/libfreertos.a -pthread -o deferred_interrupt && ./deferred_interrupt
gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include priority_inversion.c ../../freertos/build/libfreertos.a -pthread -o priority_inversion && ./priority_inversion
gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include queue_producer_consumer.c ../../freertos/build/libfreertos.a -pthread -o queue_producer_consumer && ./queue_producer_consumer
```

Files that end with an "Expected output" comment show what they print on a 64-bit Linux PC.
`priority_inversion.c` has none: on a PC the tick comes from a host timer, so on a busy
machine its tick counts can be off by one or two.
