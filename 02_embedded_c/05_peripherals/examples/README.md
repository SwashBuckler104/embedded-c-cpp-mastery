# Examples: peripherals by example

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [adc_scaling.c](adc_scaling.c) | Turning ADC counts into volts when the supply voltage moves |
| [timer_and_baud_math.c](timer_and_baud_math.c) | The arithmetic behind configuring a timer and a UART |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g adc_scaling.c -o adc_scaling && ./adc_scaling
gcc -std=c17 -Wall -Wextra -g timer_and_baud_math.c -o timer_and_baud_math && ./timer_and_baud_math
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
