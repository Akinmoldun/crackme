#!/usr/bin/env python3
"""Disassembler for the level 5 crackme virtual machine.

Usage:
    python3 disasm.py crackme5
    python3 disasm.py crackme5 --offset 0x2020 --count 90

Without --offset, it looks for the bytecode program in the .rodata section
of the ELF file. With --offset, it decodes from that raw file offset.
Decoding stops after a REJECT instruction (ACCEPT only ends the VM run; the
REJECT handler that follows it is still reachable by jumps).
"""
import argparse
import struct
import sys

# opcode -> (mnemonic, operand format, kind)
OPS = {
    0x01: ("MOVI", "r{a}, {imm16:#06x}", "imm16"),
    0x02: ("LEN", "r{a}", "reg"),
    0x03: ("LOADB", "r{a}, {imm16:#06x}", "imm16"),
    0x04: ("XORI", "r{a}, {imm8:#04x}", "imm8"),
    0x05: ("ADDI", "r{a}, {imm8:#04x}", "imm8"),
    0x06: ("XOR", "r{a}, r{b}", "regs"),
    0x07: ("CMPI", "r{a}, {imm8:#04x}", "imm8"),
    0x08: ("JMP", "L{imm16:04x}", "jump"),
    0x09: ("JZ", "L{imm16:04x}", "jump"),
    0x0A: ("JNZ", "L{imm16:04x}", "jump"),
    0x0B: ("ACCEPT", "", "halt"),   # returns "accepted"; decode continues
    0x0C: ("REJECT", "", "stop"),   # returns "rejected"; end of program
}


def read_section(path, wanted):
    """Return (virtual_address, file_offset, bytes) for an ELF64 section."""
    with open(path, "rb") as f:
        data = f.read()
    if data[:4] != b"\x7fELF" or data[4] != 2 or data[5] != 1:
        raise SystemExit("not a 64-bit little-endian ELF file")

    e_shoff = struct.unpack_from("<Q", data, 0x28)[0]
    e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHH", data, 0x3A)

    def section(i):
        return struct.unpack_from("<IIQQQQIIQQ", data, e_shoff + i * e_shentsize)

    shstr = section(e_shstrndx)
    strtab = data[shstr[4]:shstr[4] + shstr[5]]

    for i in range(e_shnum):
        sh = section(i)
        name = strtab[sh[0]:].split(b"\0", 1)[0].decode("ascii", "replace")
        if name == wanted:
            return sh[3], sh[4], data[sh[4]:sh[4] + sh[5]]
    raise SystemExit("section %s not found" % wanted)


def decode_one(buf, pos):
    """Decode one 4-byte instruction at buf[pos:]. Return (op, a, b, c, imm16)."""
    if pos + 4 > len(buf):
        raise ValueError("truncated instruction")
    op, a, b, c = buf[pos:pos + 4]
    if op not in OPS:
        raise ValueError("unknown opcode 0x%02x at %d" % (op, pos // 4))
    imm16 = b | (c << 8)
    return op, a, b, c, imm16


def find_program(rodata):
    """Find the start of the bytecode program inside .rodata."""
    # The program starts with: LEN r0 ; CMPI r0, N ; JNZ fail
    pattern = b"\x02\x00\x00\x00\x07\x00"
    start = 0
    while True:
        i = rodata.find(pattern, start)
        if i < 0:
            raise SystemExit("bytecode not found in .rodata; pass --offset")
        try:
            pos = i
            while True:
                op, _, _, _, _ = decode_one(rodata, pos)
                pos += 4
                if OPS[op][2] == "stop":
                    return i
        except ValueError:
            pass
        start = i + 1


def disassemble(buf, base_file_offset, start, count=None):
    """Return (instructions, labels). instructions are (index, raw, mnemonic, text)."""
    index = 0
    pos = start
    instructions = []
    labels = set()

    while True:
        if count is not None and index >= count:
            break
        if pos + 4 > len(buf):
            break
        try:
            op, a, b, c, imm16 = decode_one(buf, pos)
        except ValueError as exc:
            instructions.append((index, buf[pos:pos + 4], "???", str(exc)))
            break

        mnemonic, fmt, kind = OPS[op]
        operands = fmt.format(
            a=a & 3, b=b & 3, imm8=b, imm16=imm16
        )
        if kind == "jump":
            labels.add(imm16)
        instructions.append((index, bytes(buf[pos:pos + 4]), mnemonic, operands))
        index += 1
        pos += 4
        if kind == "stop":
            break

    return instructions, labels


def main():
    parser = argparse.ArgumentParser(description="Disassemble level 5 VM bytecode")
    parser.add_argument("binary", help="path to the crackme5 ELF binary")
    parser.add_argument("--offset", type=lambda s: int(s, 0),
                        help="raw file offset of the bytecode (default: auto-find in .rodata)")
    parser.add_argument("--count", type=int,
                        help="number of instructions to decode (default: until REJECT)")
    args = parser.parse_args()

    rodata_addr, rodata_off, rodata = read_section(args.binary, ".rodata")

    if args.offset is not None:
        with open(args.binary, "rb") as f:
            raw = f.read()
        start = args.offset
        source = "file offset 0x%x" % start
        buf = raw
    else:
        rel = find_program(rodata)
        buf = rodata
        start = rel
        source = "file offset 0x%x (.rodata+0x%x)" % (rodata_off + rel, rel)

    instructions, labels = disassemble(buf, start, start, args.count)

    print("; %s, %d instructions" % (source, len(instructions)))
    for index, raw, mnemonic, operands in instructions:
        if index in labels:
            print("L%04x:" % index)
        hexbytes = " ".join("%02x" % x for x in raw)
        line = "  %04x: %-11s  %-6s %s" % (index, hexbytes, mnemonic, operands)
        print(line.rstrip())


if __name__ == "__main__":
    sys.exit(main())
