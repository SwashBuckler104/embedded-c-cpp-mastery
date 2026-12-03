# 06 · Interview · Quiz: modern CMake

**Type:** quiz · **Time:** 10 min

True or false?

| # | Statement |
|---|---|
| 1 | `include_directories()` and `add_definitions()` are the preferred way to set include paths and macros in modern CMake. |
| 2 | Usage requirements marked PUBLIC propagate transitively through `target_link_libraries`. |
| 3 | `CMAKE_BUILD_TYPE` is meaningful for multi-config generators such as Ninja Multi-Config or Visual Studio. |
| 4 | A toolchain file can be switched on an existing build directory by re-running cmake with a different `-DCMAKE_TOOLCHAIN_FILE`. |
| 5 | An in-source build (`cmake .` in the source directory) is discouraged. |
| 6 | `target_compile_options(app PRIVATE -Werror)` affects targets that link `app`. |
| 7 | CTest labels let you run subsets of tests (for example `ctest -L unit`). |
| 8 | FetchContent should pin a dependency to a tag or commit rather than a moving branch. |
| 9 | A plain `file(GLOB ...)` (without `CONFIGURE_DEPENDS`) notices new source files automatically on the next build. |
| 10 | Generator expressions are evaluated when CMakeLists.txt is read, like `if()`. |
| 11 | `target_compile_features(lib PUBLIC c_std_11)` states a language requirement that consumers inherit. |
| 12 | For firmware, the linker script is usually attached with `target_link_options(fw PRIVATE -T...)`. |

Write one line per statement in [`answer.txt`](answer.txt), formatted like `1 false`.

<details><summary>Hint 1</summary>

Modern CMake is *target-based*: properties live on targets and flow along `target_link_libraries`
according to PRIVATE, PUBLIC and INTERFACE. Directory-wide commands leak settings everywhere.
</details>
<details><summary>Hint 2</summary>

Generator expressions are evaluated at generation time, per configuration, after all CMakeLists
have been read. That's why they work with multi-config generators.
</details>
<details><summary>Hint 3</summary>

The compiler is detected once per build tree and cached. Changing toolchains means a new build
directory.
</details>
