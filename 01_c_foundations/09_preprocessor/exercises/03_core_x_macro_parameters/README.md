# 03 · Core · A parameter registry generated with X-macros

**Type:** implement · **Time:** 25-30 min

A flight controller exposes tunable parameters to a ground station by name. The names, defaults
and limits must match the parameter enum exactly, and they have a habit of drifting when someone
adds a parameter in one place but not another. The fix is an **X-macro**: one list in
[`api.h`](api.h), expanded several times to generate every table.

```c
/*      name            default  min     max     */
#define PARAM_LIST(X)                              \
    X(LOOP_RATE_HZ,     400,     50,     1000)     \
    X(MAX_TILT_CDEG,    3000,    500,    4500)     \
    X(BATT_LOW_MV,      14000,   9000,   16800)    \
    X(RTL_ALT_CM,       3000,    500,    12000)    \
    X(GEOFENCE_M,       150,     10,     2000)

typedef enum { /* generated: PARAM_LOOP_RATE_HZ, ..., PARAM_COUNT */ } param_id_t;
```

Implement, in [`exercise.c`](exercise.c), using `PARAM_LIST` expansions for every table (no
hand-written per-parameter code):

```c
void        params_reset(param_store_t *s);                       /* every value = default */
const char *param_name(param_id_t id);                            /* "LOOP_RATE_HZ"; NULL if invalid */
bool        param_find(const char *name, param_id_t *id);         /* by exact name */
bool        param_set(param_store_t *s, param_id_t id, int32_t v);/* rejects out of [min, max] */
int32_t     param_get(const param_store_t *s, param_id_t id);     /* INT32_MIN if id invalid */
```

The test also checks that the tables cover every parameter, so it would catch a parameter
added to the list but missing from a table, which is the whole point.

<details><summary>Hint 1</summary>

Names: `static const char *const kNames[] = { PARAM_LIST(AS_NAME) };` with
`#define AS_NAME(name, def, lo, hi) #name,`.
</details>
<details><summary>Hint 2</summary>

Limits: an array of `{def, lo, hi}` structs from one more expansion. `#undef` each helper macro
right after using it.
</details>
<details><summary>Hint 3</summary>

Add `_Static_assert(sizeof kNames / sizeof kNames[0] == PARAM_COUNT, "...")` so a broken
expansion fails the build instead of a test.
</details>
