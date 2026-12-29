# Level 5 - Solution (SPOILER)

> **SPOILER WARNING.** This file gives away the answer and the full method.
> Try the level yourself first.

| | |
|---|---|
| **Answer** | `mini-vm-2026` |
| **Disassembler** | [disasm.py](disasm.py) (pure Python 3, no extra modules) |
| **Binary** | `crackme5` (ELF 64-bit, x86-64, stripped, no PIE) |
| **Tools** | `strings`, `readelf`, `objdump`, GDB, Python 3 |
| **Time** | about 1.5 hours |

## 1. Recon

```console
$ file crackme5
crackme5: ELF 64-bit LSB executable, x86-64, ... stripped
$ strings -tx crackme5 | grep -Ei 'password|granted|denied'
   21bc Enter password: 
   21d0 Access granted.
   21e0 Access denied.
```

`.rodata` starts at address `0x402000`, file offset `0x2000`. Between
`0x402020` and `0x402187` (360 bytes) there is a block of 4-byte groups that
looks like a program, followed by a table of 13 relative offsets at `0x402188`.
That table is a `switch` jump table.

`_start` at `0x4010f0` passes `main` at `0x401447`:

```console
  401108: mov    rdi,0x401447
```

`main` prints the prompt, reads up to 128 bytes, strips the newline, and calls
one function at `0x4011d6`:

```console
  4014bc: call   4011d6
  4014c1: test   eax,eax
  4014c3: je     4014db              # -> "Access denied."
```

So `0x4011d6` is the checker, and it is where the VM lives.

## 2. Reverse the VM (`0x4011d6`)

### State

The function sets up its locals like this:

```console
  4011e6: mov    DWORD PTR [rbp-0x50],0x0     # r0
  4011ed: mov    DWORD PTR [rbp-0x4c],0x0     # r1
  4011f4: mov    DWORD PTR [rbp-0x48],0x0     # r2
  4011fb: mov    DWORD PTR [rbp-0x44],0x0     # r3
  ...
  401209: call   strlen@plt
  40120e: mov    QWORD PTR [rbp-0x18],rax     # inlen
  401212: mov    DWORD PTR [rbp-0x4],0x0      # zero flag
  401219: mov    DWORD PTR [rbp-0x8],0x0      # pc = 0
  401220: mov    DWORD PTR [rbp-0xc],0x0      # step = 0
  401227: mov    DWORD PTR [rbp-0x1c],0x5a    # 90 instructions
  40122e: jmp    40141e                       # loop condition
```

So there are four 32-bit registers at `rbp-0x50`..`rbp-0x44`, one zero flag at
`rbp-0x4`, a program counter at `rbp-0x8`, and a fixed program length of 90
instructions. A step counter caps execution at 10000 steps.

### Fetch

```console
  401233: mov    eax,DWORD PTR [rbp-0x8]      # pc
  401236: shl    eax,0x2                      # pc * 4
  401239: cdqe
  40123b: lea    rdx,[rip+0xdde]              # 0x402020: bytecode
  401242: add    rax,rdx
  401245: mov    QWORD PTR [rbp-0x28],rax     # ins
  401249: ... movzx eax,BYTE PTR [rax]        # op = ins[0]
  40125a: ... add rax,1; movzx eax,BYTE PTR [rax]   # a = ins[1]  -> [rbp-0x30]
  40126b: ... add rax,2; movzx eax,BYTE PTR [rax]   # b = ins[2]  -> [rbp-0x34]
  40127c: ... add rax,3; movzx eax,BYTE PTR [rax]   # c = ins[3]  -> [rbp-0x38]
  401289: mov    eax,DWORD PTR [rbp-0x38]
  40128c: shl    eax,0x8
  40128f: or     eax,DWORD PTR [rbp-0x34]
  401292: mov    DWORD PTR [rbp-0x3c],eax     # imm16 = (c << 8) | b
```

Every instruction is 4 bytes: `opcode, a, b, c`. The 16-bit immediate is
little-endian in `b` and `c`.

### Dispatch

```console
  401295: cmp    DWORD PTR [rbp-0x2c],0xc     # opcode > 12 ?
  401299: ja     401417                       # yes -> return 0
  40129f: mov    eax,DWORD PTR [rbp-0x2c]     # opcode
  4012a2: lea    rdx,[rax*4+0x0]
  4012aa: lea    rax,[rip+0xed7]              # 0x402188: jump table
  4012b1: mov    eax,DWORD PTR [rdx+rax*1]
  4012b4: cdqe
  4012b6: lea    rdx,[rip+0xecb]              # 0x402188: base
  4012bd: add    rax,rdx                      # target = base + entry
  4012c0: notrack jmp rax
```

The 13 table entries at `0x402188` are signed 32-bit offsets added to
`0x402188`. Read them and map each opcode to its handler:

| Opcode | Handler | What the handler does |
|--------|---------|-----------------------|
| 0 | `0x401417` | return 0 (invalid) |
| 1 | `0x4012c3` | `r[a & 3] = imm16` |
| 2 | `0x4012db` | `r[a & 3] = inlen` |
| 3 | `0x4012f8` | `r[a & 3] = (imm16 < inlen) ? input[imm16] : 0` |
| 4 | `0x40133c` | `r[a & 3] ^= b` |
| 5 | `0x401360` | `r[a & 3] = (r[a & 3] + b) & 0xFF` |
| 6 | `0x40138b` | `r[a & 3] ^= r[b & 3]` |
| 7 | `0x4013b7` | `zero_flag = (r[a & 3] == b)` |
| 8 | `0x4013d5` | `pc = imm16` |
| 9 | `0x4013dd` | `pc = zero_flag ? imm16 : pc + 1` |
| 10 | `0x4013f3` | `pc = zero_flag ? pc + 1 : imm16` |
| 11 | `0x401409` | return 1 (accept) |
| 12 | `0x401410` | return 0 (reject) |

Notes from the handler disassembly:

- `XORI` (op 4) at `0x40133c`: `xor eax,DWORD PTR [rbp-0x34]` - the operand is
  the `b` byte.
- `ADDI` (op 5) at `0x401360`: `add edx,eax; ... movzx eax,dl` - the result is
  truncated to one byte.
- `CMPI` (op 7) at `0x4013b7`: `cmp DWORD PTR [rbp-0x34],eax; sete al` - the
  zero flag is 1 when `r[a] == b`.
- `JZ` (op 9) at `0x4013dd`: if `zero_flag == 0` it uses `pc + 1`, otherwise
  `imm16`.
- `JNZ` (op 10) at `0x4013f3`: if `zero_flag == 0` it jumps to `imm16`,
  otherwise `pc + 1`.
- `LOADB` (op 3) at `0x4012f8` compares `imm16` with the input length as
  unsigned values (`cmp rax,QWORD PTR [rbp-0x18]; jae 0x401323`).

Armed with this table, the instruction set can be written down:

```
0x01 MOVI   rA, imm16      rA = imm16
0x02 LEN    rA             rA = length of the input
0x03 LOADB  rA, offset16   rA = input[offset], or 0 when out of range
0x04 XORI   rA, imm8       rA ^= imm8
0x05 ADDI   rA, imm8       rA = (rA + imm8) & 0xFF
0x06 XOR    rA, rB         rA ^= rB
0x07 CMPI   rA, imm8       zero flag = (rA == imm8)
0x08 JMP    addr16         pc = addr
0x09 JZ     addr16         if zero flag: pc = addr
0x0A JNZ    addr16         if not zero flag: pc = addr
0x0B ACCEPT                return 1
0x0C REJECT                return 0
```

The loop condition at `0x40141e` checks `0 <= pc < 90` and
`step <= 9999`; if a limit is hit or the opcode is not in the table, the
checker returns 0.

## 3. The disassembler

[disasm.py](disasm.py) is a small standalone Python 3 disassembler for this
VM. It does three things:

1. Parses the ELF64 section headers itself (`struct` only, no libraries) to
   get `.rodata`.
2. Finds the bytecode start. Without `--offset` it looks in `.rodata` for the
   header `LEN r0 ; CMPI r0, N` and checks that decoding from there reaches a
   `REJECT`. With `--offset 0x2020` it reads the raw file offset directly.
3. Decodes 4-byte instructions, prints labels for jump targets, and stops
   after `REJECT`. `ACCEPT` is not the end of the listing: the `REJECT`
   handler after it is still a jump target.

```console
$ python3 disasm.py crackme5 | head -20
; file offset 0x2020 (.rodata+0x20), 90 instructions
  0000: 02 00 00 00  LEN    r0
  0001: 07 00 0c 00  CMPI   r0, 0x0c
  0002: 0a 00 59 00  JNZ    L0059
  0003: 01 01 5a 00  MOVI   r1, 0x005a
  0004: 03 00 00 00  LOADB  r0, 0x0000
  0005: 04 00 48 00  XORI   r0, 0x48
  0006: 05 00 aa 00  ADDI   r0, 0xaa
  0007: 06 00 01 00  XOR    r0, r1
  0008: 07 00 95 00  CMPI   r0, 0x95
  0009: 0a 00 59 00  JNZ    L0059
  000a: 06 01 00 00  XOR    r1, r0
  000b: 03 00 01 00  LOADB  r0, 0x0001
  ...
```

The full listing (90 instructions):

```text
; file offset 0x2020 (.rodata+0x20), 90 instructions
  0000: 02 00 00 00  LEN    r0
  0001: 07 00 0c 00  CMPI   r0, 0x0c
  0002: 0a 00 59 00  JNZ    L0059
  0003: 01 01 5a 00  MOVI   r1, 0x005a
  0004: 03 00 00 00  LOADB  r0, 0x0000
  0005: 04 00 48 00  XORI   r0, 0x48
  0006: 05 00 aa 00  ADDI   r0, 0xaa
  0007: 06 00 01 00  XOR    r0, r1
  0008: 07 00 95 00  CMPI   r0, 0x95
  0009: 0a 00 59 00  JNZ    L0059
  000a: 06 01 00 00  XOR    r1, r0
  000b: 03 00 01 00  LOADB  r0, 0x0001
  000c: 04 00 d0 00  XORI   r0, 0xd0
  000d: 05 00 72 00  ADDI   r0, 0x72
  000e: 06 00 01 00  XOR    r0, r1
  000f: 07 00 e4 00  CMPI   r0, 0xe4
  0010: 0a 00 59 00  JNZ    L0059
  0011: 06 01 00 00  XOR    r1, r0
  0012: 03 00 02 00  LOADB  r0, 0x0002
  0013: 04 00 64 00  XORI   r0, 0x64
  0014: 05 00 1c 00  ADDI   r0, 0x1c
  0015: 06 00 01 00  XOR    r0, r1
  0016: 07 00 0d 00  CMPI   r0, 0x0d
  0017: 0a 00 59 00  JNZ    L0059
  0018: 06 01 00 00  XOR    r1, r0
  0019: 03 00 03 00  LOADB  r0, 0x0003
  001a: 04 00 d7 00  XORI   r0, 0xd7
  001b: 05 00 b0 00  ADDI   r0, 0xb0
  001c: 06 00 01 00  XOR    r0, r1
  001d: 07 00 48 00  CMPI   r0, 0x48
  001e: 0a 00 59 00  JNZ    L0059
  001f: 06 01 00 00  XOR    r1, r0
  0020: 03 00 04 00  LOADB  r0, 0x0004
  0021: 04 00 f6 00  XORI   r0, 0xf6
  0022: 05 00 84 00  ADDI   r0, 0x84
  0023: 06 00 01 00  XOR    r0, r1
  0024: 07 00 31 00  CMPI   r0, 0x31
  0025: 0a 00 59 00  JNZ    L0059
  0026: 06 01 00 00  XOR    r1, r0
  0027: 03 00 05 00  LOADB  r0, 0x0005
  0028: 04 00 9e 00  XORI   r0, 0x9e
  0029: 05 00 8e 00  ADDI   r0, 0x8e
  002a: 06 00 01 00  XOR    r0, r1
  002b: 07 00 29 00  CMPI   r0, 0x29
  002c: 0a 00 59 00  JNZ    L0059
  002d: 06 01 00 00  XOR    r1, r0
  002e: 03 00 06 00  LOADB  r0, 0x0006
  002f: 04 00 b0 00  XORI   r0, 0xb0
  0030: 05 00 48 00  ADDI   r0, 0x48
  0031: 06 00 01 00  XOR    r0, r1
  0032: 07 00 53 00  CMPI   r0, 0x53
  0033: 0a 00 59 00  JNZ    L0059
  0034: 06 01 00 00  XOR    r1, r0
  0035: 03 00 07 00  LOADB  r0, 0x0007
  0036: 04 00 71 00  XORI   r0, 0x71
  0037: 05 00 7c 00  ADDI   r0, 0x7c
  0038: 06 00 01 00  XOR    r0, r1
  0039: 07 00 fd 00  CMPI   r0, 0xfd
  003a: 0a 00 59 00  JNZ    L0059
  003b: 06 01 00 00  XOR    r1, r0
  003c: 03 00 08 00  LOADB  r0, 0x0008
  003d: 04 00 d0 00  XORI   r0, 0xd0
  003e: 05 00 19 00  ADDI   r0, 0x19
  003f: 06 00 01 00  XOR    r0, r1
  0040: 07 00 23 00  CMPI   r0, 0x23
  0041: 0a 00 59 00  JNZ    L0059
  0042: 06 01 00 00  XOR    r1, r0
  0043: 03 00 09 00  LOADB  r0, 0x0009
  0044: 04 00 cb 00  XORI   r0, 0xcb
  0045: 05 00 bf 00  ADDI   r0, 0xbf
  0046: 06 00 01 00  XOR    r0, r1
  0047: 07 00 41 00  CMPI   r0, 0x41
  0048: 0a 00 59 00  JNZ    L0059
  0049: 06 01 00 00  XOR    r1, r0
  004a: 03 00 0a 00  LOADB  r0, 0x000a
  004b: 04 00 ca 00  XORI   r0, 0xca
  004c: 05 00 80 00  ADDI   r0, 0x80
  004d: 06 00 01 00  XOR    r0, r1
  004e: 07 00 c2 00  CMPI   r0, 0xc2
  004f: 0a 00 59 00  JNZ    L0059
  0050: 06 01 00 00  XOR    r1, r0
  0051: 03 00 0b 00  LOADB  r0, 0x000b
  0052: 04 00 e8 00  XORI   r0, 0xe8
  0053: 05 00 1a 00  ADDI   r0, 0x1a
  0054: 06 00 01 00  XOR    r0, r1
  0055: 07 00 80 00  CMPI   r0, 0x80
  0056: 0a 00 59 00  JNZ    L0059
  0057: 06 01 00 00  XOR    r1, r0
  0058: 0b 00 00 00  ACCEPT
L0059:
  0059: 0c 00 00 00  REJECT
```

You can get the same listing by hand from the jump table and the
`objdump -s -j .rodata crackme5` bytes; the disassembler just makes it fast
and repeatable.

## 4. Read the program

The prologue is simple:

```
0: LEN  r0
1: CMPI r0, 12        ; the password must be 12 characters
2: JNZ  L0059         ; wrong length -> REJECT
3: MOVI r1, 0x005a    ; running state seed
```

Then there are 12 identical 7-instruction blocks, one per character `i`:

```
LOADB r0, i           ; r0 = input[i]
XORI  r0, a_i
ADDI  r0, b_i         ; r0 = ((input[i] ^ a_i) + b_i) & 0xFF
XOR   r0, r1          ; r0 ^= state
CMPI  r0, c_i         ; must equal c_i
JNZ   L0059           ; else REJECT
XOR   r1, r0          ; state ^= r0   (on success r0 == c_i, so state ^= c_i)
```

So for each position `i`:

```
t_i = ((p_i XOR a_i) + b_i) AND 0xFF
t_i XOR s_i = c_i
s_{i+1} = s_i XOR c_i
```

Solving backwards for `p_i`:

```
p_i = (((c_i XOR s_i) - b_i) AND 0xFF) XOR a_i
```

The state starts at `s_0 = 0x5A` and, on the success path, evolves only from
the constants: `s_{i+1} = s_i XOR c_i`.

### Solver

This script parses the disassembler output and inverts the blocks:

```python
import re, sys

lines = open(sys.argv[1]).read().splitlines()
blocks, cur = [], {}
for line in lines:
    m = re.search(r'\b(LOADB|XORI|ADDI|CMPI)\s+(.*)', line)
    if not m:
        continue
    op, rest = m.group(1), m.group(2)
    if op == 'LOADB':
        cur = {'off': int(rest.split(',')[1], 16)}
    elif op == 'XORI':
        cur['xor'] = int(rest.split(',')[1], 16)
    elif op == 'ADDI':
        cur['add'] = int(rest.split(',')[1], 16)
    elif op == 'CMPI' and 'off' in cur:
        cur['cmp'] = int(rest.split(',')[1], 16)
        blocks.append(cur)

state = 0x5a
pw = bytearray()
for b in sorted(blocks, key=lambda x: x['off']):
    pw.append((((b['cmp'] ^ state) - b['add']) & 0xff) ^ b['xor'])
    state ^= b['cmp']
print(bytes(pw).decode())
```

```console
$ python3 disasm.py crackme5 > listing.txt
$ python3 solve_l5.py listing.txt
mini-vm-2026
```

Step by step:

| i | a_i | b_i | c_i | state s_i | char |
|---|-----|-----|-----|-----------|------|
| 0 | 0x48 | 0xaa | 0x95 | 0x5a | `m` |
| 1 | 0xd0 | 0x72 | 0xe4 | 0xcf | `i` |
| 2 | 0x64 | 0x1c | 0x0d | 0x2b | `n` |
| 3 | 0xd7 | 0xb0 | 0x48 | 0x26 | `i` |
| 4 | 0xf6 | 0x84 | 0x31 | 0x6e | `-` |
| 5 | 0x9e | 0x8e | 0x29 | 0x5f | `v` |
| 6 | 0xb0 | 0x48 | 0x53 | 0x76 | `m` |
| 7 | 0x71 | 0x7c | 0xfd | 0x25 | `-` |
| 8 | 0xd0 | 0x19 | 0x23 | 0xd8 | `2` |
| 9 | 0xcb | 0xbf | 0x41 | 0xfb | `0` |
| 10 | 0xca | 0x80 | 0xc2 | 0xba | `2` |
| 11 | 0xe8 | 0x1a | 0x80 | 0x78 | `6` |

## 5. Verify

```console
$ printf 'mini-vm-2026\n' | ./crackme5
Enter password: Access granted.
$ echo $?
0
$ printf 'mini-vm-2025\n' | ./crackme5
Enter password: Access denied.
$ printf 'short\n' | ./crackme5
Enter password: Access denied.
```

In GDB, the `ACCEPT` handler at `0x401409` is reached only when the input is
correct:

```console
$ printf 'mini-vm-2026\n' > in.txt
$ gdb -q -batch crackme5 -ex 'b *0x401409' -ex 'run < in.txt' -ex continue
Breakpoint 1, 0x0000000000401409 in ?? ()
Access granted.
```

## Takeaway

Reverse the interpreter first: find the state, the fetch, the dispatch table,
and write down each handler. Then write a disassembler for the bytecode before
reading the program. With the listing in front of you, the bytecode turns into
a plain per-character check that can be inverted block by block. When the
pattern repeats (here: 7 instructions x 12), write a small script instead of
doing the arithmetic by hand.
