# Examples: HAL design in C

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [driver_interface.c](driver_interface.c) | An interface in C: a table of function pointers plus a context pointer |
| [opaque_handle/](opaque_handle/) | Using a module only through an opaque handle |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g driver_interface.c -o driver_interface && ./driver_interface
cd opaque_handle && gcc -std=c17 -Wall -Wextra -g main.c filter.c -o opaque_handle && ./opaque_handle && cd ..
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
