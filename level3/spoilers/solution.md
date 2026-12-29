# Level 3 - Solution (SPOILER)

> **SPOILER WARNING.** This file gives away the answer and the full method.
> Try the level yourself first.

| | |
|---|---|
| **Example** | username `alice` -> serial `92DC-8734-E670-1CA7` |
| **Keygen** | [keygen.py](keygen.py) (works for any accepted username) |
| **Binary** | `crackme3` (ELF 64-bit, x86-64, stripped, no PIE) |
| **Tools** | `strings`, `objdump`, GDB, Python 3 |
| **Time** | about 45 minutes |

## 1. Orientation

```console
$ file crackme3
crackme3: ELF 64-bit LSB executable, x86-64, ... stripped
$ strings -tx crackme3 | grep -Ei 'username|serial|granted|denied|%'
   2008 %4x-%4x-%4x-%4x
   2018 Username: 
   2028 Username must be 3 to 16 characters long.
   2058 Username has invalid characters.
   2079 Serial: 
   2082 Access denied.
   2091 Access granted.
```

The serial format is visible at once: four groups of up to four hex digits,
separated by dashes.

Find `main` from the entry point `0x401110`:

```console
  401128: mov    rdi,0x40140d        # main
  40112f: call   QWORD PTR [rip+0x2ea3]  # __libc_start_main
```

`main` at `0x40140d` does this:

1. Reads the username and strips the newline.
2. Checks the length is 3..16 (`cmp ...,0x2; jbe bad`, `cmp ...,0x10; jbe ok`).
3. Checks every byte is greater than `0x20` and at most `0x7e`
   (`cmp al,0x20; jbe bad`, `cmp al,0x7e; jbe ok`).
4. Reads the serial.
5. Calls `0x401332(serial, &entered)` - checks the format and parses four
   16-bit values into the stack array at `rbp-0x98`.
6. Calls `0x401212(username, &expected)` - derives four 16-bit values into
   the stack array at `rbp-0xa0`.
7. Compares the two arrays word by word:

```console
  4015c8: movzx  edx,WORD PTR [rbp-0x98]    # entered[0]
  4015cf: movzx  eax,WORD PTR [rbp-0xa0]    # expected[0]
  4015d6: cmp    dx,ax
  4015d9: jne    40162a                      # -> "Access denied."
  4015db: movzx  edx,WORD PTR [rbp-0x96]    # entered[1]
  4015e2: movzx  eax,WORD PTR [rbp-0x9e]    # expected[1]
  4015e9: cmp    dx,ax
  4015ec: jne    40162a
  ... same for [2] and [3] ...
  401614: lea    rax,[rip+0xa76]            # 0x402091 "Access granted."
```

There is no secret to compare against: the four expected words are computed
from the username.

## 2. The serial format check (`0x401332`)

Call it `parse_serial`. Its disassembly is a straight line:

- `strlen(s) == 0x13` (19 characters), else return 0.
- `s[4] == '-'`, `s[9] == '-'`, `s[14] == '-'` (`cmp al,0x2d`), else return 0.
- `sscanf(s, "%4x-%4x-%4x-%4x", &v0, &v1, &v2, &v3) == 4`, else return 0.
- Stores the four values as 16-bit words at `out[0]` ... `out[3]`.

So the only job of this function is format validation and hex parsing.

## 3. The derivation (`0x401212`)

Call it `derive_serial(const char *user, uint16_t out[4])`. It uses one small
helper at `0x4011f6`, which is just `rotl32(x, n)`:

```console
  401204: mov    eax,DWORD PTR [rbp-0x8]    # n
  401207: mov    edx,DWORD PTR [rbp-0x4]    # x
  40120a: mov    ecx,eax
  40120c: rol    edx,cl                      # x << n | x >> (32 - n)
  40120e: mov    eax,edx
```

Now the state and loop of `0x401212`:

```console
  401226: mov    DWORD PTR [rbp-0x4],0x1234abcd     # a
  40122d: mov    DWORD PTR [rbp-0x8],0x5a5a5a5a     # b
  401234: mov    DWORD PTR [rbp-0xc],0x0            # i = 0
  40123b: mov    rax,QWORD PTR [rbp-0x28]           # p = user
  40123f: mov    QWORD PTR [rbp-0x18],rax
  401243: jmp    4012b0                             # while (*p != 0)
```

Per character (`0x401245` - `0x4012ac`):

```console
  401245: mov    rax,QWORD PTR [rbp-0x18]
  401249: movzx  eax,BYTE PTR [rax]                 # *p
  40124c: movzx  eax,al
  40124f: mov    DWORD PTR [rbp-0x1c],eax           # c = (unsigned char)*p
  401252: mov    eax,DWORD PTR [rbp-0x1c]
  401255: xor    DWORD PTR [rbp-0x4],eax            # a ^= c
  401258: mov    eax,DWORD PTR [rbp-0x4]
  40125b: imul   eax,eax,0x1000193                  # a *= 0x01000193
  401261: mov    DWORD PTR [rbp-0x4],eax
  401264: mov    eax,DWORD PTR [rbp-0x4]
  401267: mov    esi,0x7
  40126c: mov    edi,eax
  40126e: call   4011f6                             # a = rotl32(a, 7)
  401273: mov    DWORD PTR [rbp-0x4],eax
  401276: mov    eax,DWORD PTR [rbp-0xc]            # i
  401279: add    eax,0x1
  40127c: imul   eax,DWORD PTR [rbp-0x1c]           # (i + 1) * c
  401280: add    DWORD PTR [rbp-0x8],eax            # b += (i + 1) * c
  401283: mov    eax,DWORD PTR [rbp-0x4]
  401286: xor    DWORD PTR [rbp-0x8],eax            # b ^= a
  401289: mov    eax,DWORD PTR [rbp-0x8]
  40128c: imul   eax,eax,0x85ebca6b                 # b *= 0x85EBCA6B
  401292: mov    DWORD PTR [rbp-0x8],eax
  401295: mov    eax,DWORD PTR [rbp-0x8]
  401298: mov    esi,0xb
  40129d: mov    edi,eax
  40129f: call   4011f6                             # b = rotl32(b, 11)
  4012a4: mov    DWORD PTR [rbp-0x8],eax
  4012a7: add    QWORD PTR [rbp-0x18],0x1           # p++
  4012ac: add    DWORD PTR [rbp-0xc],0x1            # i++
  4012b0: mov    rax,QWORD PTR [rbp-0x18]
  4012b4: movzx  eax,BYTE PTR [rax]
  4012b7: test   al,al
  4012b9: jne    401245
```

Final mix (`0x4012bb` - `0x40130b`):

```console
  4012bb: mov    eax,DWORD PTR [rbp-0xc]            # i (number of characters)
  4012be: imul   eax,eax,0x9e3779b9
  4012c4: xor    DWORD PTR [rbp-0x4],eax            # a ^= i * 0x9E3779B9
  4012c7: mov    eax,DWORD PTR [rbp-0x4]
  4012ca: add    DWORD PTR [rbp-0x8],eax            # b += a
  4012cd: mov    eax,DWORD PTR [rbp-0x8]
  4012d0: shr    eax,0xf
  4012d3: xor    DWORD PTR [rbp-0x8],eax            # b ^= b >> 15
  4012d6: mov    eax,DWORD PTR [rbp-0x8]
  4012d9: imul   eax,eax,0x2c1b3c6d
  4012df: mov    DWORD PTR [rbp-0x8],eax            # b *= 0x2C1B3C6D
  4012e2: mov    eax,DWORD PTR [rbp-0x8]
  4012e5: shr    eax,0xc
  4012e8: xor    DWORD PTR [rbp-0x8],eax            # b ^= b >> 12
  4012eb: mov    eax,DWORD PTR [rbp-0x8]
  4012ee: xor    DWORD PTR [rbp-0x4],eax            # a ^= b
  4012f1: mov    eax,DWORD PTR [rbp-0x4]
  4012f4: shr    eax,0x10
  ...  out[0] = (uint16_t)(a >> 16)
        out[1] = (uint16_t)(a & 0xFFFF)
        out[2] = (uint16_t)(b >> 16)
        out[3] = (uint16_t)(b & 0xFFFF)
```

All arithmetic is 32-bit wrapped (C `uint32_t`). The x86 `imul`/`add`/`xor`/
`shr`/`rol` instructions work modulo 2^32, so the instruction listing is the
exact specification.

In C-like pseudocode:

```
a = 0x1234ABCD
b = 0x5A5A5A5A
for i, c in enumerate(user):
    a ^= c
    a = (a * 0x01000193) mod 2^32
    a = rotl32(a, 7)
    b = (b + c * (i + 1)) mod 2^32
    b ^= a
    b = (b * 0x85EBCA6B) mod 2^32
    b = rotl32(b, 11)
a ^= (len(user) * 0x9E3779B9) mod 2^32
b = (b + a) mod 2^32
b ^= b >> 15
b = (b * 0x2C1B3C6D) mod 2^32
b ^= b >> 12
a ^= b
serial = "%04X-%04X-%04X-%04X" % (a >> 16, a & 0xFFFF, b >> 16, b & 0xFFFF)
```

## 4. Check against the binary in GDB

To get a test vector, stop right after the call to `0x401212` and dump the
expected array at `rbp-0xa0`:

```console
$ printf 'alice\n0000-0000-0000-0000\n' > in.txt
$ gdb -q crackme3
(gdb) b *0x4015c8             # first instruction after call 0x401212
(gdb) run < in.txt
Breakpoint 1, 0x00000000004015c8 in ?? ()
(gdb) x/4hx $rbp-0xa0
0x7ec73fa60920: 0x92dc  0x8734  0xe670  0x1ca7
```

That is `92DC-8734-E670-1CA7` for `alice`. The comparison then fails because
the typed serial was all zeros.

## 5. The keygen

[keygen.py](keygen.py) is the Python mirror of the loop above. It uses the same
constants and applies `& 0xFFFFFFFF` after every multiply, add, and shift, and
after every rotate.

```console
$ python3 keygen.py alice
92DC-8734-E670-1CA7
$ printf 'alice\n92DC-8734-E670-1CA7\n' | ./crackme3
Username: Serial: Access granted.
```

More test vectors from the same keygen, all verified against the binary:

| Username | Serial |
|----------|--------|
| `alice` | `92DC-8734-E670-1CA7` |
| `bob` | `E7BD-BD88-74D8-5199` |
| `root` | `F66E-3B06-E962-F12F` |
| `crackme-ladder` | `5DD4-EEBC-32A9-6254` |
| `abc` | `99BF-1BFC-4B14-3C6D` |
| `0123456789ABCDEF` | `917B-3020-7658-1228` |

The binary accepts lowercase hex digits too (the `%4x` conversion is
case-insensitive), and rejects a serial with one wrong digit.

## Takeaway

On a stripped binary, follow the data from `main`: the two calls before the
comparison are the format parser and the derivation. Rebuild the derivation
with explicit 32-bit masking, confirm one test vector under GDB, then test the
keygen on many usernames against the real binary.
