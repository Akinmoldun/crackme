# Crackme Ladder

Five small C crackmes with writeups. Each level adds one skill, from reading
plain strings in a binary to writing a disassembler for a small virtual
machine. Everything here is built from source so you can inspect, rebuild and
break it freely.

Every level folder holds its C source, a Makefile, a short README and a
prebuilt x86-64 Linux binary. **Levels 2 to 5 are built and stripped with
`strip --strip-all` before solving.** Level 1 is left unstripped on purpose.
Solve each level from the binary alone first, then read the spoiler.

## Levels

| Level | Topic | Skill | Difficulty | Binary |
|-------|-------|-------|------------|--------|
| [1](level1/) | Plaintext password | Find strings, follow the comparison in a debugger | 1/10 - Beginner | `crackme1` (not stripped) |
| [2](level2/) | XOR-hidden password | Spot a decoding loop and reverse it | 2/10 - Easy | `crackme2` (stripped) |
| [3](level3/) | Username-based serial | Rebuild the algorithm and write a keygen | 5/10 - Medium | `crackme3` (stripped) |
| [4](level4/) | Anti-debugging | Defeat a `ptrace` check by patching or in GDB | 6/10 - Medium | `crackme4` (stripped) |
| [5](level5/) | Mini virtual machine | Reverse a bytecode VM and write a disassembler | 8/10 - Hard | `crackme5` (stripped) |

## Build

```sh
make            # build all levels
make strip      # build all levels and strip levels 2..5
make clean
```

Each level also has its own Makefile, for example `make -C level2`.
The binaries were built with GCC 13.3 on Ubuntu 24.04 (x86-64) with
`-O0 -Wall -Wextra -fno-stack-protector -no-pie`. The addresses in the
spoilers match that build. Rebuilding with another compiler may move the
addresses, but the method stays the same.

## Spoilers

The walkthrough for each level is a separate file inside a `spoilers/` folder.
**Do not open them until you have tried the level.** The folders also hold the
solver scripts: the keygen for level 3, the bypass for level 4 and the
disassembler for level 5.

- [Level 1 spoiler](level1/spoilers/solution.md) - plaintext password
- [Level 2 spoiler](level2/spoilers/solution.md) - XOR-hidden password
- [Level 3 spoiler](level3/spoilers/solution.md) - username-based serial, plus [keygen.py](level3/spoilers/keygen.py)
- [Level 4 spoiler](level4/spoilers/solution.md) - anti-debugging, plus [bypass notes](level4/spoilers/bypass.md)
- [Level 5 spoiler](level5/spoilers/solution.md) - mini virtual machine, plus [disasm.py](level5/spoilers/disasm.py)

## Tools

The spoilers were written with tools that are free and easy to get:
`strings`, `objdump`, `readelf`, `xxd`, GDB and Python 3. Ghidra is not
required for any level, but the static-analysis steps translate directly to
its Listing and Decompiler windows.

## Legal note

These binaries are toy puzzles written for this repo. Do not use the methods
on software you do not own or have permission to test.
