# Level 4 - Solution (SPOILER)

> **SPOILER WARNING.** This file gives away the answer and the full method.
> Try the level yourself first.

| | |
|---|---|
| **Answer** | `tr4c3-m3-1f-y0u-c4n` |
| **Bypasses** | GDB: zero `$rax` after the `ptrace` call. Patch: replace the call with `xor eax,eax`. |
| **Binary** | `crackme4` (ELF 64-bit, x86-64, stripped, no PIE) |
| **Tools** | `strings`, `objdump`, `readelf`, GDB, Python 3 |
| **Time** | about 30 minutes |

## 1. See the anti-debug check work

```console
$ ./crackme4
Enter password: 
$ gdb -q ./crackme4
(gdb) run
Enter password: Debugger detected. Access denied.
[Inferior 1 (process ...) exited with code 01]
```

Under GDB the program exits before it reads a password.

`strings` shows the messages and nothing that looks like a password:

```console
$ strings -tx crackme4 | grep -Ei 'debug|password|granted|denied'
   2028 Debugger detected. Access denied.
   204a Enter password: 
   205e Access granted.
   206e Access denied.
```

## 2. Find the check

The entry point is `0x401110`; `_start` passes `main` at `0x4012b0`:

```console
  401128: mov    rdi,0x4012b0        # main
```

`main` starts by calling a function at `0x401276` and testing its return
value:

```console
  4012b0: endbr64
  ...
  4012bc: call   401276
  4012c1: test   eax,eax
  4012c3: je     4012de              # no debugger -> ask for password
  4012c5: lea    rax,[rip+0xd5c]     # 0x402028 "Debugger detected. Access denied."
  ...
  4012d4: mov    eax,0x1
  4012d9: jmp    40137a              # return 1
```

The function at `0x401276` is the anti-debug check:

```console
  40127e: mov    ecx,0x0
  401283: mov    edx,0x0
  401288: mov    esi,0x0
  40128d: mov    edi,0x0             # request = PTRACE_TRACEME (0), pid 0, addr 0, data 0
  401292: mov    eax,0x0             # no vector-register args to ptrace
  401297: call   401100 <ptrace@plt>
  40129c: cmp    rax,0xffffffffffffffff
  4012a0: jne    4012a9              # ptrace succeeded -> no debugger
  4012a2: mov    eax,0x1             # ptrace returned -1 -> debugger attached
  4012a7: jmp    4012ae
  4012a9: mov    eax,0x0
  4012ae: pop    rbp
  4012af: ret
```

`ptrace(PTRACE_TRACEME, 0, 0, 0)` returns `-1` with `EPERM` when the process
is already being traced (GDB started it with `PTRACE_TRACEME` itself), and
returns `0` when no tracer is attached. So the function returns "debugger
attached" exactly when `ptrace` returns `-1`.

## 3. Bypass in GDB

Break right after the `ptrace` call, replace the return value with `0` (so
the check sees "no debugger"), and continue:

```console
$ printf 'tr4c3-m3-1f-y0u-c4n\n' > good.txt
$ gdb -q crackme4
(gdb) b *0x40129c             # cmp rax,-1 after call ptrace@plt
(gdb) run < good.txt
Breakpoint 1, 0x000000000040129c in ?? ()
(gdb) p/d $rax
$1 = -1                        # ptrace failed, as expected under a tracer
(gdb) set $rax=0
(gdb) continue
Enter password: Access granted.
[Inferior 1 (process ...) exited normally]
```

With `rax = 0`, `cmp rax,-1` is not equal, the `jne` at `0x4012a0` jumps to
`0x4012a9`, and the function returns 0. `main` then takes the normal path.

A second GDB route: break at `0x4012bc` (`call 401276`), skip the call with
`set $rip = 0x4012c1` and `set $eax = 0`, then continue. Or at `0x4012c3`,
just `set $rip = 0x4012de`.

## 4. Recover the password

`main` calls `0x4011f6` with the typed input at `0x401347`. That function is
the password check:

```console
  401206: mov    QWORD PTR [rbp-0x10],0x13   # n = 19
  ...
  401215: call   strlen@plt
  40121a: cmp    QWORD PTR [rbp-0x10],rax    # strlen(input) == 19 ?
  40121e: je     401227
  ...
  401231: mov    rdx,QWORD PTR [rbp-0x18]    # input
  401235: mov    rax,QWORD PTR [rbp-0x8]     # i
  401239: add    rax,rdx
  40123c: movzx  eax,BYTE PTR [rax]          # input[i]
  40123f: xor    eax,0x6b                    # input[i] ^ 0x6b
  401242: mov    edx,eax
  401244: lea    rcx,[rip+0xdc5]             # 0x402010: secret bytes
  40124b: mov    rax,QWORD PTR [rbp-0x8]
  40124f: add    rax,rcx
  401252: movzx  eax,BYTE PTR [rax]          # secret[i]
  401255: cmp    dl,al
  401257: je     401260                      # equal -> next byte
  401259: mov    eax,0x0                     # mismatch -> return 0
  ...
  401260: add    QWORD PTR [rbp-0x8],0x1     # i++
  401265: mov    rax,QWORD PTR [rbp-0x8]
  401269: cmp    rax,QWORD PTR [rbp-0x10]
  40126d: jb     401231
  40126f: mov    eax,0x1                     # all 19 bytes matched
```

The encoded bytes are the 19 bytes at `0x402010`:

```console
$ objdump -s -j .rodata crackme4 | sed -n '5,6p'
 402010 1f195f08 58460658 465a0d46 125b1e46  .._.XF.XFZ.F.[.F
 402020 085f0500 00000000 44656275 67676572  ._......Debugger
```

Decode them with the `0x6b` XOR from the loop:

```python
secret = bytes.fromhex("1f195f0858460658465a0d46125b1e46085f05")
print(bytes(b ^ 0x6b for b in secret))   # b'tr4c3-m3-1f-y0u-c4n'
```

(The same loop shows the answer in GDB: break at `0x401255` and compare `dl`
with `al`, or just look at the input once the bypass works.)

## 5. Patch the binary

The `ptrace` call at address `0x401297` is 5 bytes:

```console
  401297: e8 64 fe ff ff    call   401100 <ptrace@plt>
```

Replace it with code that returns "no debugger" and does nothing else:

```
31 c0        xor    eax,eax
90 90 90     nop; nop; nop
```

Find the file offset. The executable `LOAD` segment maps file offset `0x1000`
to virtual address `0x401000`, so for this binary:

```
file offset = virtual address - 0x400000
```

`0x401297 - 0x400000 = 0x1297`. Confirm the bytes and patch them:

```console
$ od -A x -t x1 -j 0x1297 -N 5 crackme4
001297 e8 64 fe ff ff
$ python3 - <<'EOF'
data = bytearray(open("crackme4", "rb").read())
assert data[0x1297:0x129c] == bytes.fromhex("e864feffff")
data[0x1297:0x129c] = bytes.fromhex("31c0909090")
open("crackme4_patched", "wb").write(data)
EOF
$ chmod +x crackme4_patched
$ od -A x -t x1 -j 0x1297 -N 5 crackme4_patched
001297 31 c0 90 90 90
```

Now `rax` is 0 when the check compares it with `-1`, so `debugger_attached`
returns 0, both with and without a debugger:

```console
$ printf 'tr4c3-m3-1f-y0u-c4n\n' | ./crackme4_patched
Enter password: Access granted.
$ echo $?
0
$ gdb -q ./crackme4_patched
(gdb) run < good.txt
Enter password: Access granted.
```

### One-byte alternative

Patch the conditional jump in `main` instead. At `0x4012c3` the bytes are
`74 19` (`je 0x4012de`). Change `0x74` (`je`) to `0xeb` (`jmp`), so `main`
always takes the "no debugger" path, whatever the check returns:

```python
data = bytearray(open("crackme4", "rb").read())
assert data[0x12c3] == 0x74
data[0x12c3] = 0xEB
open("crackme4_patched_jmp", "wb").write(data)
```

This patched copy also prints `Access granted.` for the password, under GDB
and without it. The difference is that the patched `ptrace` call no longer
runs at all, while the one-byte patch still calls `ptrace` and ignores the
answer.

## 6. Verify

```console
$ printf 'tr4c3-m3-1f-y0u-c4n\n' | ./crackme4
Enter password: Access granted.
$ echo $?
0
$ printf 'tr4c3-m3-1f-y0u-c4n\n' | ./crackme4_patched
Enter password: Access granted.
```

## Takeaway

A single `PTRACE_TRACEME` check is easy to defeat: find the call, force its
return value in the debugger, or overwrite the call with `xor eax,eax` (or
flip the branch that acts on the result). Remember that a virtual address is
not a file offset; use the `LOAD` segment mapping (or the section table) to
convert before patching.
