# Level 4 - Bypass recipes (SPOILER)

> **SPOILER WARNING.** Quick copy-paste recipes for level 4. Addresses and
> offsets match the prebuilt `crackme4` (GCC 13.3, `-O0 -no-pie`).

## GDB: open the program under a debugger

```text
b *0x40129c        # first instruction after call ptrace@plt (in 0x401276)
run                # stops with rax = -1 while traced
set $rax = 0       # pretend ptrace returned 0
continue           # prompt appears; type the password
```

One-liner for the shell:

```sh
printf 'tr4c3-m3-1f-y0u-c4n\n' > in.txt
gdb -q -batch crackme4 \
  -ex 'b *0x40129c' -ex 'run < in.txt' -ex 'set $rax=0' -ex 'continue'
```

## Static patch A: remove the `ptrace` call

`call ptrace@plt` at `0x401297` (5 bytes, file offset `0x1297`) becomes
`xor eax,eax; nop; nop; nop`.

```sh
python3 - <<'EOF'
data = bytearray(open("crackme4", "rb").read())
assert data[0x1297:0x129c] == bytes.fromhex("e864feffff")  # call 401100
data[0x1297:0x129c] = bytes.fromhex("31c0909090")          # xor eax,eax; nop*3
open("crackme4_patched", "wb").write(data)
EOF
chmod +x crackme4_patched
printf 'tr4c3-m3-1f-y0u-c4n\n' | ./crackme4_patched   # Access granted.
```

## Static patch B: one byte, flip the branch

In `main`, `je 0x4012de` at `0x4012c3` (bytes `74 19`) becomes `jmp 0x4012de`
(`eb 19`). File offset `0x12c3`.

```sh
python3 - <<'EOF'
data = bytearray(open("crackme4", "rb").read())
assert data[0x12c3] == 0x74
data[0x12c3] = 0xEB
open("crackme4_patched_jmp", "wb").write(data)
EOF
chmod +x crackme4_patched_jmp
printf 'tr4c3-m3-1f-y0u-c4n\n' | ./crackme4_patched_jmp   # Access granted.
```

## Offset reminder

`LOAD` segment 2: file offset `0x1000` -> virtual address `0x401000`.
So `file_offset = vaddr - 0x400000` for this binary. Always check with
`readelf -l crackme4`; a different build can use other offsets.

## Password

The check at `0x4011f6` compares `input[i] ^ 0x6b` with the 19 bytes at
`0x402010`. XOR those bytes with `0x6b` to get `tr4c3-m3-1f-y0u-c4n`.
