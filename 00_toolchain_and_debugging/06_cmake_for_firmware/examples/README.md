# Examples: CMake for firmware projects

| Folder | What it shows |
|---|---|
| [telemetry_project/](telemetry_project/) | A minimal modern-CMake project: one library, one application and one test, with usage requirements on targets |

## Build and run

You need CMake 3.16 or newer (`sudo apt install cmake`). From this folder:

```sh
cd telemetry_project
cmake -S . -B build && cmake --build build && ctest --test-dir build && ./build/telemetry_demo
```

- `cmake -S . -B build` configures: it reads `CMakeLists.txt` and writes a build system into
  `build/`.
- `cmake --build build` compiles and links.
- `ctest --test-dir build` runs the test registered with `add_test()`.

Read [CMakeLists.txt](telemetry_project/CMakeLists.txt) next to the lesson: every line has
a comment saying why it is there. Delete `build/` to start again from scratch.
