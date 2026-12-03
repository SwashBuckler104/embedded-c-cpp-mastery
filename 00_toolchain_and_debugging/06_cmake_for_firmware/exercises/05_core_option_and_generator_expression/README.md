# 05 · Core · Build options and generator expressions

**Type:** implement · **Time:** 20-25 min

Firmware builds come in variants: logging compiled in or out, verbose diagnostics only in debug
builds. Do it the CMake way in [`exercise/CMakeLists.txt`](exercise/CMakeLists.txt):

- an `option(LOG_ENABLED ...)`, default `ON`, that builds the `log` library from `log_uart.c` when
  `ON` and from `log_null.c` when `OFF`;
- the definition `LOG_VERBOSE=1` for the **Debug** configuration only, using a generator expression
  (not an `if(CMAKE_BUILD_TYPE ...)`).

The test builds three variants and checks what `log_demo` prints:

| Configure options | Expected output |
|---|---|
| `-DCMAKE_BUILD_TYPE=Debug` | `log: uart verbose` |
| `-DCMAKE_BUILD_TYPE=Release` | `log: uart quiet` |
| `-DCMAKE_BUILD_TYPE=Debug -DLOG_ENABLED=OFF` | `log: null` |

<details><summary>Hint 1</summary>

`option(NAME "description" ON)` creates a cached boolean, and `if(NAME)` reads it at configure time.
</details>
<details><summary>Hint 2</summary>

`$<$<CONFIG:Debug>:LOG_VERBOSE=1>` expands to `LOG_VERBOSE=1` in Debug and to nothing otherwise.
</details>
<details><summary>Hint 3</summary>

Why not `if(CMAKE_BUILD_TYPE STREQUAL Debug)`? With multi-config generators (Visual Studio, Xcode,
Ninja Multi-Config) the configuration is chosen at build time, and `CMAKE_BUILD_TYPE` is empty.
</details>
