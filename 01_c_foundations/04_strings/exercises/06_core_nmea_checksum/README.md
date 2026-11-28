# 06 · Core · Validate an NMEA sentence checksum

**Type:** implement · **Time:** 25-30 min

An NMEA 0183 sentence looks like `$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47`.
The two hex digits after `*` are the XOR of every character strictly between `$` and `*`. A
GNSS driver must reject sentences with a bad or missing checksum before parsing any field,
because one flipped bit in a latitude moves the robot by kilometres.

```c
typedef enum { NMEA_OK, NMEA_NO_START, NMEA_NO_CHECKSUM, NMEA_BAD_HEX, NMEA_MISMATCH } nmea_status_t;

/* Validate `s` (may end in "\r\n", which is ignored). On NMEA_OK, *payload_len
 * (if not NULL) is the number of characters between '$' and '*'. */
nmea_status_t nmea_check(const char *s, size_t *payload_len);
```

| Input | Result |
|---|---|
| doesn't start with `$` | `NMEA_NO_START` |
| no `*`, or fewer than 2 characters after it | `NMEA_NO_CHECKSUM` |
| the 2 characters aren't hex digits (either case is fine) | `NMEA_BAD_HEX` |
| anything other than nothing, `\r\n` or `\n` after the 2 digits | `NMEA_BAD_HEX` |
| the checksum doesn't match | `NMEA_MISMATCH` |

## Constraints
- No `sscanf`/`strtol` (embedded parsers often avoid the heavy library), no heap.
- Don't depend on the locale (`isxdigit` does, in theory). Use explicit character ranges.
- Read nothing past the terminating `'\0'` (exact-size buffers under ASan).

**Expected complexity:** O(n).

<details><summary>Hint 1</summary>

Walk from `s + 1`, XOR-ing characters until you hit `'*'` or `'\0'`. Reaching `'\0'` first
means there's no checksum.
</details>
<details><summary>Hint 2</summary>

Write `static int hex_value(char c)` returning 0-15, or -1 for a non-hex character. Check both
characters exist (that neither is `'\0'`) before reading the second one.
</details>
<details><summary>Hint 3</summary>

After the two digits, accept only `""`, `"\n"` or `"\r\n"`, using `strcmp` on the remainder.
</details>
