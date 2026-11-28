# 04 · Core · Find the bug: the rollback that doesn't roll back

**Type:** find the bug · **Time:** 15-20 min

A parameter service lets a ground station tune PID gains in flight. Each update is applied to
the active configuration, then the whole configuration is validated. If validation fails, the
service must roll back to exactly what was there before.

```c
typedef struct { float kp, ki, kd; } pid_gains_t;
typedef struct { uint32_t version; size_t n_axes; pid_gains_t *axes; } pid_config_t;

typedef struct {
    pid_config_t active;                      /* active.axes points at the caller's table */
    pid_config_t backup;
    pid_gains_t  backup_axes[PARAMS_MAX_AXES];
} param_service_t;

void params_init(param_service_t *ps, pid_gains_t *table, size_t n_axes);
bool params_update(param_service_t *ps, size_t axis, pid_gains_t g,
                   bool (*validate)(const pid_config_t *cfg));
```

In the field, a typo sent `kp = -4.0`. Validation correctly rejected it, the log says "rolled
back to version 3", and the version number did go back. But the roll axis kept flying on the
negative gain. Find the bug in [`exercise.c`](exercise.c) and fix it without changing the
types.

<details><summary>Hint 1</summary>

What exactly does `ps->backup = ps->active;` copy?
</details>
<details><summary>Hint 2</summary>

Struct assignment copies the `axes` *pointer*, not the table it points at. The backup and the
active configuration share one table, so the "backup" changes along with the update.
</details>
<details><summary>Hint 3</summary>

Take a deep copy: copy the table into `backup_axes` (`memcpy`, `n_axes` elements), and make
`backup.axes` point there. On rollback, copy the table back into the caller's table, and
restore only the scalar fields, so `active.axes` still points at the caller's table.
</details>
