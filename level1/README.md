# Level 1 - Plaintext password

| | |
|---|---|
| **Difficulty** | 1/10 - Beginner |
| **Skills** | finding strings, static analysis, following a comparison in a debugger |
| **Binary** | `crackme1` (not stripped, on purpose) |

## Run

```sh
make
./crackme1
```

## Goal

Find the password that makes the program print `Access granted.`.

## Hints

1. The password sits in the binary as plain text. Look at its strings.
2. To see the check happen, set a breakpoint on the string comparison and
   look at the two arguments.

## Spoiler

The full walkthrough is in [spoilers/solution.md](spoilers/solution.md), and
the source code is in [spoilers/crackme1.c](spoilers/crackme1.c). Do not open
them until you have tried the level yourself.
