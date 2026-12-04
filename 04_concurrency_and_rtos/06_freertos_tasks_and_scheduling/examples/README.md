# Examples: FreeRTOS tasks and scheduling

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [delay_vs_delay_until.c](delay_vs_delay_until.c) | Two ways to make a task periodic, and why one of them drifts |
| [priorities_and_starvation.c](priorities_and_starvation.c) | Equal priorities share the CPU, a lower one can starve |
| [task_states.c](task_states.c) | The states a FreeRTOS task can be in, and how to ask for one |
| [two_tasks_priorities.c](two_tasks_priorities.c) | Create FreeRTOS tasks with static memory, run them, stop them |

## Build and run

These programs run on the FreeRTOS kernel. Build it once with `tools/fetch_freertos.sh`
from the repository root (see [../../freertos/README.md](../../freertos/README.md)).

```sh
gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include delay_vs_delay_until.c ../../freertos/build/libfreertos.a -pthread -o delay_vs_delay_until && ./delay_vs_delay_until
gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include priorities_and_starvation.c ../../freertos/build/libfreertos.a -pthread -o priorities_and_starvation && ./priorities_and_starvation
gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include task_states.c ../../freertos/build/libfreertos.a -pthread -o task_states && ./task_states
gcc -std=c17 -Wall -Wextra -g -I../../freertos/build/include two_tasks_priorities.c ../../freertos/build/libfreertos.a -pthread -o two_tasks_priorities && ./two_tasks_priorities
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC.
On a microcontroller the same code behaves the same way: the kernel is identical, only the
port underneath differs.
