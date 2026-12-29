# Crackme Ladder

Five small C programs for practicing basic reverse engineering.

| Level | Name | Skill | Difficulty |
|---|---|---|---|
| [1](level1/) | Plaintext password | Finding strings and checking a comparison | 1/10 - Beginner |
| [2](level2/) | XOR-hidden password | Reversing a simple decode loop | 2/10 - Easy |
| [3](level3/) | Username-based serial | Rebuilding a hash and writing a keygen | 5/10 - Medium |
| [4](level4/) | Anti-debugging | Bypassing a `ptrace` check and patching | 6/10 - Medium |
| [5](level5/) | Mini virtual machine | Reading a bytecode VM and writing a disassembler | 8/10 - Hard |

## How to play

Run `make` to build all levels, or `make -C level1` for one level. Run the binary in that folder (for example, `./level1/crackme1`) and try to get `Access granted.` using only the binary.

Levels 2 through 5 are stripped after building. Level 1 is left unstripped.

## Solutions

Each level's walkthrough, source code, and helper scripts are inside that level's `spoilers/` folder. Open them after trying the binary.

## My notes

I built this repo to practice basic reverse engineering on small C programs.

- What took the longest: [Level 5 took the longest: mapping the VM opcodes from the dispatch jump table, writing the disassembler, and inverting the rolling XOR check by hand would have been too slow without a script.]

## Note

Use these methods only on software you own or have permission to test.
