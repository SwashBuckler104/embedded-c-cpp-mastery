# 03 · Core · Find the bug: the library its own users can't compile against

**Type:** find the bug · **Time:** 15 min

A small project (in [`project/`](project/)) has an `imu` library and an application that uses it.
The library builds. The application fails with `imu/imu.h: No such file or directory`, and when
someone "fixes" that by adding the include path to the application too, it fails again with
`#error "IMU_RATE_HZ must be defined..."`.

Fix [`exercise/CMakeLists.txt`](exercise/CMakeLists.txt) so that linking against `imu` is all the
application needs: no settings duplicated on `imu_app`.

The test runs a real, stand-alone build of your `CMakeLists.txt` and then the application:

```sh
ctest --preset debug -L exercise -R private_include --output-on-failure
# or by hand:
cmake -S 00_toolchain_and_debugging/06_cmake_for_this_repo/exercises/03_core_find_bug_private_include/exercise -B /tmp/imu
cmake --build /tmp/imu && /tmp/imu/imu_app
```

<details><summary>Hint 1</summary>

`target_link_libraries(app PRIVATE lib)` gives `app` the library's *usage requirements*: its PUBLIC
and INTERFACE properties. Its PRIVATE properties stay with the library.
</details>
<details><summary>Hint 2</summary>

Who includes `imu/imu.h`? Both `imu.c` and `main.c`. And who expands `IMU_RATE_HZ`? The header, so
every file that includes it.
</details>
<details><summary>Hint 3</summary>

Make both PUBLIC. Use INTERFACE for settings only consumers need (header-only libraries), and PRIVATE
for settings only the library's own `.c` files need (warnings, internal macros).
</details>
