# Level 1 - Solution (SPOILER)

> **SPOILER WARNING.** This file gives away the answer and the full method.
> Try the level yourself first.

| | |
|---|---|
| **Answer** | `blueberry-pancakes-42` |
| **Binary** | `crackme1` (ELF 64-bit, x86-64, not stripped, no PIE) |
| **Tools** | `strings`, `objdump`, GDB |
| **Time** | about 5 minutes |

## 1. Find the strings

The password is stored as plain text, so start with the strings of the binary:

```console
$ strings -tx crackme1 | grep -Ei 'blueberry|password|granted|denied'
   2004 blueberry-pancakes-42
   201a Enter password: 
   202e Access granted.
   203e Access denied.
```

`blueberry-pancakes-42` sits next to the prompt and the two result messages.
It is almost certainly the password. Now confirm it.

## 2. Follow the comparison (static)

`main` asks for input, removes the newline, and calls `check_password`. The
symbol is still in the binary because level 1 is not stripped.

```console
$ objdump -d -M intel crackme1 | sed -n '/<check_password>:/,/^$/p'
00000000004011d6 <check_password>:
  4011d6: endbr64
  4011da: push   rbp
  4011db: mov    rbp,rsp
  4011de: sub    rsp,0x10
  4011e2: mov    QWORD PTR [rbp-0x8],rdi
  4011e6: mov    rax,QWORD PTR [rbp-0x8]
  4011ea: lea    rdx,[rip+0xe13]        # 402004 <_IO_stdin_used+0x4>
  4011f1: mov    rsi,rdx
  4011f4: mov    rdi,rax
  4011f7: call   4010d0 <strcmp@plt>
  4011fc: test   eax,eax
  4011fe: sete   al
  401201: movzx  eax,al
  401204: leave
  401205: ret
```

The function loads one pointer from its argument (`rdi`, the typed input) and
one pointer from `0x402004` (the string from step 1) and calls `strcmp`.
`test eax,eax; sete al` turns "the strings are equal" into a return value of 1.
`main` prints `Access granted.` when the return value is not zero.

`0x402004` is the virtual address of `blueberry-pancakes-42`. `strings -tx`
prints the file offset, which is also `0x2004` here because the `.rodata`
section has the same offset as its address in this non-PIE binary.

If you use Ghidra, the Strings window shows the same text. Its cross-reference
leads to `check_password`, and the decompiler window shows a call to
`strcmp(input, "blueberry-pancakes-42")`.

## 3. Follow the comparison in GDB

Run the program under GDB with a wrong password and stop at the call to
`strcmp`:

```console
$ echo wrong-guess > in.txt
$ gdb -q ./crackme1
(gdb) b *0x4011f7              # the call strcmp@plt in check_password
(gdb) run < in.txt
Breakpoint 1, 0x00000000004011f7 in check_password ()
(gdb) x/s $rdi
0x7ee5afd2c980: "wrong-guess"
(gdb) x/s $rsi
0x402004:       "blueberry-pancakes-42"
(gdb) finish
Value returned is $1 = 21
(gdb) continue
Access denied.
```

At the call, `rdi` holds the typed input and `rsi` holds the expected
password. `finish` shows `strcmp` returned 21, which is non-zero, so
`check_password` returns 0 and `main` denies access.

`b strcmp` also works: GDB stops at the libc implementation with the same two
arguments in `rdi` and `rsi`.

## 4. Verify

```console
$ printf 'blueberry-pancakes-42\n' | ./crackme1
Enter password: Access granted.
$ echo $?
0
```

## Takeaway

On easy crackmes the secret is often still plain text in `.rodata`. Compare
strings against the code that uses them, and put a breakpoint on the string
comparison to see both sides of the check.
