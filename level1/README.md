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

The full walkthrough is in [spoilers/solution.md](spoilers/solution.md).
Do not open it until you have tried the level yourself.

Spoiler alert (hover or select to read the answer):
<details>
<summary>Answer</summary>

`blueberry-pancakes-42`

</details>
