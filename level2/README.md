# Level 2 - XOR-hidden password

| | |
|---|---|
| **Difficulty** | 2/10 - Easy |
| **Skills** | work with a stripped binary, spot a decoding loop, reverse it |
| **Binary** | `crackme2` (stripped with `strip --strip-all`) |

## Run

```sh
make
./crackme2
```

## Goal

Find the password that makes the program print `Access granted.`.
The password is not in the binary as plain text. The program stores it
XOR-encoded and decodes it at runtime.

## Hints

1. `strings` gives you the prompt and the result messages, but not the
   password. The encoded bytes and the key are both in `.rodata`.
2. The decode loop XORs each encoded byte with a small repeating key.
   Find the loop in the disassembly and write down the key schedule.
3. In GDB, stop at the comparison after the decode loop and read the decoded
   buffer from memory. That gives the answer without reimplementing the loop.
4. To check your understanding, reimplement the loop in Python and decode the
   bytes from `.rodata` directly.

## Spoiler

The full walkthrough is in [spoilers/solution.md](spoilers/solution.md), and
the source code is in [spoilers/crackme2.c](spoilers/crackme2.c). Do not open
them until you have tried the level yourself.
