# Level 4 - Anti-debugging

| | |
|---|---|
| **Difficulty** | 6/10 - Medium |
| **Skills** | recognise an anti-debugging check, bypass it in GDB, patch a binary |
| **Binary** | `crackme4` (stripped with `strip --strip-all`) |

## Run

```sh
make
./crackme4
```

## Goal

The program refuses to start when a debugger is attached from the beginning:

```console
$ gdb -q ./crackme4
(gdb) run
Enter password: Debugger detected. Access denied.
```

1. Find the check and bypass it in GDB, so the normal password prompt appears
   while GDB is attached.
2. Recover the password and get `Access granted.` under GDB.
3. Make a patched copy of the binary that skips the check without a debugger.

## Hints

1. The check is a call to `ptrace` that fails when the process is already
   being traced. Find `ptrace@plt` in the disassembly and follow the branch
   on its return value.
2. In GDB you can zero the return value right after the call, or force the
   jump that leads to the failure message.
3. For a static patch, replace the call with code that returns "no debugger",
   or patch the conditional jump. The file offset is not the virtual address:
   check the `LOAD` segments with `readelf -l`.
4. The password itself is XOR-hidden, like level 2, so you still have to
   recover it after the bypass.

## Spoiler

The walkthrough is in [spoilers/solution.md](spoilers/solution.md) and the
source code is in [spoilers/crackme4.c](spoilers/crackme4.c). Quick copy-paste
recipes for the GDB bypass and the binary patch are in
[spoilers/bypass.md](spoilers/bypass.md). Do not open them until you have
tried the level yourself.
