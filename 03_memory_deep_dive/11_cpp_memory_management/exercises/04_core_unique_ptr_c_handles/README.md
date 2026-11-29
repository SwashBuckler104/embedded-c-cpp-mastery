# 04 · Core · `unique_ptr` with a custom deleter for C driver handles

**Type:** implement · **Time:** 25 min

Vendor SDKs and drivers are usually C: `sensor_open` returns a handle, and `sensor_close` must be
called exactly once for it on every path. `std::unique_ptr` with a custom deleter turns that rule
into something the compiler enforces, at no cost in size when the deleter is stateless:

```cpp
struct SensorCloser { void operator()(sensor* s) const noexcept; };
using SensorPtr = std::unique_ptr<sensor, SensorCloser>;

SensorPtr open_sensor(int bus, int addr);       // empty on failure

struct ImuRig { SensorPtr accel, gyro, mag; };  // I2C 0x18, 0x68, 0x1E
bool rig_open(ImuRig& rig, int bus);            // all or nothing
```

`rig_open` opens three sensors. If any open fails, it closes the ones it already opened (in
reverse order) and leaves `rig` exactly as it was: the **strong guarantee**. If all succeed, the
rig's previous sensors are closed and replaced.

The stub in [`exercise.cpp`](exercise.cpp) is written as C would be, and leaks. Declarations are in
[`api.hpp`](api.hpp); the test provides a fake driver that counts open handles and bad closes.

```sh
ctest --preset debug -L exercise -R unique_ptr_c_handles --output-on-failure
```

**Follow-up:** why is `sizeof(SensorPtr) == sizeof(sensor*)`? What changes if the deleter is a
function pointer (`std::unique_ptr<sensor, void (*)(sensor*)>`)?

<details><summary>Hint 1</summary>

The deleter is one line. `unique_ptr` never calls it with `nullptr`.
</details>
<details><summary>Hint 2</summary>

Make each handle a `SensorPtr` local the moment it's opened. Early returns then clean up by
themselves. Move the three locals into `rig` only at the end.
</details>
<details><summary>Answer to the follow-up</summary>

An empty class type takes no space in `unique_ptr` (libraries store it with the empty-base or
`[[no_unique_address]]` optimisation). A function-pointer deleter must be stored, so the
`unique_ptr` doubles in size, and the call goes through the pointer unless the optimiser can see
its value.
</details>
