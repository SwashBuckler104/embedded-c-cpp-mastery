# 05 · Core · Find the bug: trusting offsets from an untrusted file

**Type:** find the bug · **Time:** 20 min

A firmware-update tool lists the sections of the `.elf` it's about to flash, like `readelf -S`.
Section names aren't stored in the section headers: each header has an `sh_name` offset into a
string table section (`.shstrtab`, whose index is `e_shstrndx` in the ELF header).

```c
/* Name of section `index`, or NULL if the index, the string table or the name are
 * out of bounds or the name isn't NUL-terminated inside the string table. */
const char *elf_section_name(const uint8_t *img, size_t len, uint16_t index);
```

ELF64 section header (64 bytes each): `sh_name` u32 at +0, `sh_type` u32 at +4, `sh_flags`
u64 at +8, `sh_addr` u64 at +16, `sh_offset` u64 at +24, `sh_size` u64 at +32, ...

The function in [`exercise.c`](exercise.c) works on every real file the team tried. A fuzzer
fed it a slightly corrupted `.elf`, and the tool crashed while printing the name. Under ASan:
`heap-buffer-overflow`. Find every missing check and fix the function. The header parsing is
correct, so the bug is in the name lookup.

<details><summary>Hint 1</summary>

List every number the function reads from the file and then uses as an offset or size. Each one
is attacker-controlled.
</details>
<details><summary>Hint 2</summary>

There are three: the string table's `sh_offset` and `sh_size` (does the table lie inside the
image?), and the section's `sh_name` (is it inside the table?).
</details>
<details><summary>Hint 3</summary>

Even with a valid start offset, the name must have its `'\0'` *inside* the string table:
`memchr(name, '\0', table_size - sh_name)`. Otherwise the caller's `printf("%s")` runs off the
end.
</details>
