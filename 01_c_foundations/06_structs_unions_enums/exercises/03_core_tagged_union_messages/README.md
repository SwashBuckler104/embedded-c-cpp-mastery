# 03 · Core · Dispatch tagged-union messages into robot state

**Type:** implement · **Time:** 25-30 min

A flight controller's message bus carries one `msg_t` per sensor update: a tag plus a union
of payloads. Write the constructors and the dispatcher that folds messages into the vehicle
state.

```c
typedef enum { MSG_IMU = 1, MSG_GPS = 2, MSG_BATTERY = 3, MSG_ARM = 4 } msg_type_t;

typedef struct { int16_t accel_mg[3]; int16_t gyro_mdps[3]; } imu_t;          /* body frame, FRD */
typedef struct { int32_t lat_e7, lon_e7; int32_t alt_mm; uint8_t sats; } gps_t; /* WGS84 */
typedef struct { uint16_t millivolts; int16_t milliamps; } battery_t;
typedef struct { bool arm; } arm_cmd_t;

typedef struct {
    msg_type_t type;
    union { imu_t imu; gps_t gps; battery_t batt; arm_cmd_t arm; } u;
} msg_t;

typedef struct {
    imu_t last_imu;
    gps_t last_fix;     bool has_fix;      /* valid fix: sats >= 6 */
    uint16_t battery_mv; bool low_battery; /* low: below 14000 mV */
    bool armed;
    uint32_t rejected;  /* messages refused (unknown type, or an illegal command) */
} vehicle_t;

msg_t msg_imu(const int16_t accel_mg[3], const int16_t gyro_mdps[3]);
msg_t msg_gps(int32_t lat_e7, int32_t lon_e7, int32_t alt_mm, uint8_t sats);
msg_t msg_battery(uint16_t millivolts, int16_t milliamps);
msg_t msg_arm(bool arm);

bool vehicle_apply(vehicle_t *v, const msg_t *m);  /* false if the message was rejected */
```

Rules for `vehicle_apply`:
- `MSG_IMU`: store it.
- `MSG_GPS`: store the fix and set `has_fix` only if `sats >= 6`. Otherwise keep the previous
  fix, clear `has_fix`, and still return true (the message was valid).
- `MSG_BATTERY`: store the voltage and update `low_battery`.
- `MSG_ARM`: arming is refused (reject, return false) if there's no GPS fix or the battery is
  low. Disarming is always accepted.
- Any other tag: count it in `rejected` and return false. Only ever read the union member that
  matches the tag.

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

Constructors can return a compound literal:
`return (msg_t){.type = MSG_BATTERY, .u.batt = {millivolts, milliamps}};`. Arrays inside a struct
can't be assigned directly, so copy them element by element or with `memcpy`.
</details>
<details><summary>Hint 2</summary>

A `switch (m->type)` with a `default:` for unknown tags. Every rejected message increments
`rejected`, including a refused arm command.
</details>
<details><summary>Hint 3</summary>

Assigning a whole member struct is fine: `v->last_imu = m->u.imu;`.
</details>
