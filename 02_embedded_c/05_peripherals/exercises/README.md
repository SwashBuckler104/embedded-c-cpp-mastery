# Exercises: peripherals by example

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Choose prescaler and auto-reload for a timer frequency](01_warmup_timer_config/exercise.c) |
| 02 | warm-up | write code | [Compute a UART baud-rate register and its error](02_warmup_uart_baud/exercise.c) |
| 03 | core | write code | [Interrupt-driven UART transmit with a ring buffer](03_core_uart_tx_interrupt/exercise.c) |
| 04 | core | write code | [More ADC resolution by oversampling, and supply-independent volts](04_core_adc_oversampling/exercise.c) |
| 05 | core | write code | [Receive a UART stream with circular DMA](05_core_dma_circular_rx/exercise.c) |
| 06 | core | find the bug | [The 1 kHz PWM that isn't](06_core_find_bug_pwm_period/exercise.c) |
| 07 | interview | write code | [Read and write sensor registers over I2C](07_interview_i2c_register_access/exercise.c) |
| 08 | interview | quiz | [Peripherals and buses](08_interview_peripheral_quiz/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_timer_config
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

**Quizzes:** fill in the `answers[]` array near the top of the file, then build and
run. Each answer prints `PASS` or `FAIL`. The checks compare a hash of your answer, so
the file doesn't give the answers away. `solution.c` has them, with the reasons.

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
