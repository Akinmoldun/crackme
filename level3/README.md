# Level 3 - Username-based serial

| | |
|---|---|
| **Difficulty** | 5/10 - Medium |
| **Skills** | reverse a stripped binary, rebuild a custom hash, write a keygen |
| **Binary** | `crackme3` (stripped with `strip --strip-all`) |

## Run

```sh
make
./crackme3
```

## Rules

- The username must be 3 to 16 printable ASCII characters (no spaces).
- The serial has the form `XXXX-XXXX-XXXX-XXXX`, where each `X` is a hex digit.
- Each username has one correct serial.

## Goal

For a username you choose, find the serial that makes the program print
`Access granted.`. Then write a keygen that prints a valid serial for any
accepted username.

## Hints

1. The serial parser only checks the format. The real check compares four
   16-bit numbers with four values derived from the username.
2. The derivation is one loop over the username: two 32-bit state words,
   multiplies, XORs and rotates. A short final mix produces the four groups.
3. Watch for 32-bit wrap-around and the rotate amounts. All arithmetic is on
   unsigned 32-bit values. The character index (`i + 1`) is part of the mix.
4. A debugger shows the four expected 16-bit values for one username. That
   gives you a test vector and helps you check each step of your rebuilt
   algorithm.

## Spoiler

The walkthrough is in [spoilers/solution.md](spoilers/solution.md), the source
code is in [spoilers/crackme3.c](spoilers/crackme3.c), and the finished keygen
is [spoilers/keygen.py](spoilers/keygen.py). Do not open them until you have
tried the level yourself.
