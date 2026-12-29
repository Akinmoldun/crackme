# Level 2 - Solution (SPOILER)

> **SPOILER WARNING.** This file gives away the answer and the full method.
> Try the level yourself first.

| | |
|---|---|
| **Answer** | `xor-is-not-encryption` |
| **Binary** | `crackme2` (ELF 64-bit, x86-64, stripped, no PIE) |
| **Tools** | `strings`, `readelf`, `objdump`, GDB, Python 3 |
| **Time** | about 15 minutes |

## 1. Look at the stripped binary

```console
$ file crackme2
crackme2: ELF 64-bit LSB executable, x86-64, ... stripped
$ nm crackme2
nm: crackme2: no symbols
$ strings -tx crackme2 | grep -Ei 'password|granted|denied'
   2034 YEnter password: 
   2049 Access granted.
   2059 Access denied.
```

The `Y` before `Enter password:` is byte `0x59`, the last byte of the encoded
password. The password itself is not in the strings output.

## 2. Find the data in `.rodata`

```console
$ objdump -s -j .rodata crackme2
 402000 01000200 00000000 00000000 00000000  ................
 402010 37a95ce1 00000000 00000000 00000000  7.\.............
 402020 4fc62ecc 5eda718f 58dd7184 59ca2e98  O...^.q.X.q.Y...
 402030 47dd358e 59456e74 65722070 61737377  G.5.YEnter passw
 402040 6f72643a 20000d0a 00416363 65737320  ord: ....Access 
 402050 6772616e 7465642e 00416363 65737320  granted..Access 
 402060 64656e69 65642e00                    denied..
```

There are two small blobs before the prompt:

- `0x402010`: `37 a9 5c e1` (4 bytes) - looks like a key.
- `0x402020`: 21 bytes, ending at `0x402034`, right before the prompt at
  `0x402035`. The bytes look random, so this is probably the encoded password.

`.rodata` starts at address `0x402000` and file offset `0x2000` in this
non-PIE binary, so a virtual address `0x4020xx` is file offset `0x20xx`.

## 3. Find `main` and the decode loop

The entry point is `0x4010f0`. `_start` passes the address of `main` as the
first argument to `__libc_start_main`:

```console
$ objdump -d -M intel crackme2 | sed -n '/4010f0:/,/401115:/p'
  4010f0: endbr64
  ...
  401108: mov    rdi,0x401290        # main
  40110f: call   QWORD PTR [rip+0x2ec3]  # __libc_start_main
```

`main` at `0x401290` prints the prompt, calls `fgets`, strips the newline with
`strcspn`, and calls the function at `0x401248`:

```console
  401305: call   401248
  40130a: test   eax,eax
  40130c: je     401324              # -> "Access denied."
```

`0x401248` is `check_password`. It decodes a stack buffer and compares it
with the input:

```console
  40125c: mov    edx,0x15             # n = 21 bytes
  401261: lea    rcx,[rip+0xdb8]      # 0x402020: hidden bytes
  401268: mov    rsi,rcx
  40126b: mov    rdi,rax              # buffer at rbp-0x20
  40126e: call   4011d6               # decode(out, hidden, 21)
  ...
  401281: call   4010d0 <strcmp@plt>  # strcmp(input, decoded)
```

`0x4011d6` is `decode`. Here is the loop:

```console
  4011ea: mov    QWORD PTR [rbp-0x8],0x0        # i = 0
  4011f2: jmp    40122d                          # test i < n

  4011f4: mov    rdx,QWORD PTR [rbp-0x20]        # in
  4011f8: mov    rax,QWORD PTR [rbp-0x8]         # i
  4011fc: add    rax,rdx
  4011ff: movzx  ecx,BYTE PTR [rax]              # ecx = in[i]
  401202: mov    rax,QWORD PTR [rbp-0x8]         # i
  401206: and    eax,0x3                         # i & 3
  401209: mov    rdx,rax
  40120c: lea    rax,[rip+0xdfd]                 # 0x402010: key
  401213: movzx  eax,BYTE PTR [rdx+rax*1]        # key[i & 3]
  401217: xor    ecx,eax                         # in[i] ^ key[i & 3]
  401219: mov    rdx,QWORD PTR [rbp-0x18]        # out
  40121d: mov    rax,QWORD PTR [rbp-0x8]         # i
  401221: add    rax,rdx
  401224: mov    edx,ecx
  401226: mov    BYTE PTR [rax],dl               # out[i] = result
  401228: add    QWORD PTR [rbp-0x8],0x1         # i++
  40122d: mov    rax,QWORD PTR [rbp-0x8]
  401231: cmp    rax,QWORD PTR [rbp-0x28]        # i < n ?
  401235: jb     4011f4

  401242: mov    BYTE PTR [rax],0x0              # out[n] = 0
```

So the algorithm is a repeating-key XOR:

```
decoded[i] = hidden[i] ^ key[i % 4]     for i in 0 .. 20
```

`check_password` then calls `strcmp(input, decoded)` and returns 1 when the
result is 0.

## 4. Two ways to get the password

### In GDB (no reimplementation needed)

Stop at the `strcmp` call inside `check_password` and read both arguments:

```console
$ echo AAAA > in.txt
$ gdb -q crackme2
(gdb) b *0x401281              # call strcmp@plt in check_password
(gdb) run < in.txt
Breakpoint 1, 0x0000000000401281 in ?? ()
(gdb) x/s $rdi
0x7eb6ecaa8980: "AAAA"
(gdb) x/s $rsi
0x7eb6ecaa8950: "xor-is-not-encryption"
```

`rdi` is the typed input and `rsi` is the freshly decoded buffer, so the
answer is on screen. This is the fast route on any crackme: find the
comparison after the decoding, do not bother reversing the decoding.

### In Python (rebuild the loop)

To prove the loop is understood, decode the `.rodata` bytes directly:

```python
key = bytes.fromhex("37a95ce1")
enc = bytes.fromhex("4fc62ecc5eda718f58dd718459ca2e9847dd358e59")
pw = bytes(b ^ key[i % 4] for i, b in enumerate(enc))
print(pw)      # b'xor-is-not-encryption'
```

The 21 encoded bytes are exactly the bytes from `0x402020` to `0x402034`.

## 5. Verify

```console
$ printf 'xor-is-not-encryption\n' | ./crackme2
Enter password: Access granted.
$ echo $?
0
```

## Takeaway

XOR with a key stored in the same binary is hiding, not encryption. The
decoded password also has to exist in memory for `strcmp` to use it, so a
breakpoint on the comparison reveals it even without reading the loop.
