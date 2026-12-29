# Level 5 - Mini virtual machine

| | |
|---|---|
| **Difficulty** | 8/10 - Hard |
| **Skills** | reverse a bytecode interpreter, recover an instruction set, write a disassembler |
| **Binary** | `crackme5` (stripped with `strip --strip-all`) |

## Run

```sh
make
./crackme5
```

## Goal

The binary does not compare your input directly. It runs a small bytecode
program on a tiny virtual machine to decide. Recover the VM's instruction
set, write a disassembler for its bytecode, and use the disassembly to find
the password that prints `Access granted.`.

## Hints

1. The C code is mostly one dispatch loop: four registers, one zero flag and
   a program counter. Ignore the prompt and focus on the `switch` on the
   opcode byte.
2. Each instruction is 4 bytes: opcode, `a`, `b`, `c`. 16-bit immediates and
   jump targets are little-endian in `b` and `c`.
3. The bytecode is one array in `.rodata`, 360 bytes long. `objdump -s -j
   .rodata crackme5` shows it in hex; `readelf -S crackme5` gives the file
   offset.
4. Write the disassembler first. Reading 90 instructions in hex by hand is
   slow and easy to get wrong.
5. The program checks the input length, then checks one input character per
   block. The blocks keep a running XOR state in `r1`, so you cannot read
   the password from the constants alone. Invert the block one step at a time.

## Spoiler

The walkthrough is in [spoilers/solution.md](spoilers/solution.md), the source
code is in [spoilers/crackme5.c](spoilers/crackme5.c) and
[spoilers/bytecode.h](spoilers/bytecode.h), and the finished disassembler is
[spoilers/disasm.py](spoilers/disasm.py). Do not open them until you have
tried the level yourself.
