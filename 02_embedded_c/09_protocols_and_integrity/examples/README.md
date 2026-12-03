# Examples: protocols and integrity

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [crc_variants.c](crc_variants.c) | One CRC algorithm, many parameter sets, each checked against its standard value |
| [slip_framing.c](slip_framing.c) | SLIP (RFC 1055), the simplest way to cut a byte stream into packets |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g crc_variants.c -o crc_variants && ./crc_variants
gcc -std=c17 -Wall -Wextra -g slip_framing.c -o slip_framing && ./slip_framing
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
