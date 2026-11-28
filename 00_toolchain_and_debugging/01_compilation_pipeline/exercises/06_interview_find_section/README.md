# 06 · Interview · Find a section by name, then find your variables in it

**Type:** implement · **Time:** 30-40 min

"Where does a global variable live, and how would you prove it?" Answer it with code: find a
section by name in the running program's own ELF file, then check that a variable's run-time
address falls inside that section.

```c
typedef struct {
    uint32_t type;      /* sh_type: 1 PROGBITS, 8 NOBITS (.bss), ... */
    uint64_t flags;     /* sh_flags: 0x1 WRITE, 0x2 ALLOC, 0x4 EXECINSTR */
    uint64_t addr;      /* sh_addr: link-time virtual address */
    uint64_t offset;    /* sh_offset: where its bytes are in the file (meaningless for NOBITS) */
    uint64_t size;      /* sh_size */
} elf_section_t;

bool elf_find_section(const uint8_t *img, size_t len, const char *name, elf_section_t *out);
```

Return false if the image is malformed (bad header, a table outside the file, a string table
outside the file, an unterminated name) or there's no section with exactly that name. Validate
every offset, as in exercise 05.

The test then does what `readelf -S` plus a debugger would: it computes the *load bias* of the
position-independent executable (the difference between run-time and link-time addresses) and
checks that `&g_zeroed` lies inside `.bss`, `&g_initialised` inside `.data`, and a function
inside `.text`.

## Follow-ups
- Why does `.bss` have a size but take no space in the file?
- On a Cortex-M, what would `sh_addr` be for `.data`, and where are its initial values stored?
  (Hint: the program header's `p_vaddr` vs `p_paddr`, "VMA vs LMA".)
- Why are section headers optional at run time while program headers are not?

<details><summary>Hint 1</summary>

Reuse the validated header logic from exercise 04 and the name lookup from exercise 05, then loop
over all section headers comparing names.
</details>
<details><summary>Hint 2</summary>

`sh_type` is at offset 4 (u32), `sh_flags` at 8, `sh_addr` at 16, `sh_offset` at 24 and `sh_size`
at 32 (all u64) within each 64-byte section header.
</details>
<details><summary>Hint 3</summary>

Compare names with `strcmp` only after proving the name is terminated inside the string table.
</details>
