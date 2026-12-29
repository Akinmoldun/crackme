#!/usr/bin/env python3
"""Keygen for crackme ladder level 3 (username-based serial).

Usage:
    python3 keygen.py <username>

Prints the serial in the form XXXX-XXXX-XXXX-XXXX.
"""
import sys

MASK32 = 0xFFFFFFFF


def rotl32(x: int, n: int) -> int:
    return ((x << n) | (x >> (32 - n))) & MASK32


def derive_serial(user: bytes) -> str:
    """Mirror of derive_serial() at 0x401212 in the stripped crackme3."""
    a = 0x1234ABCD
    b = 0x5A5A5A5A

    for i, c in enumerate(user):
        a ^= c
        a = (a * 0x01000193) & MASK32
        a = rotl32(a, 7)

        b = (b + c * (i + 1)) & MASK32
        b ^= a
        b = (b * 0x85EBCA6B) & MASK32
        b = rotl32(b, 11)

    n = len(user)
    a ^= (n * 0x9E3779B9) & MASK32
    b = (b + a) & MASK32
    b ^= b >> 15
    b = (b * 0x2C1B3C6D) & MASK32
    b ^= b >> 12
    a ^= b

    return "%04X-%04X-%04X-%04X" % (a >> 16, a & 0xFFFF, b >> 16, b & 0xFFFF)


def main() -> None:
    if len(sys.argv) != 2:
        sys.exit("usage: keygen.py <username>")

    try:
        user = sys.argv[1].encode("ascii")
    except UnicodeEncodeError:
        sys.exit("username must be printable ASCII without spaces")

    if not (3 <= len(user) <= 16):
        sys.exit("username must be 3 to 16 characters long")
    if any(c < 0x21 or c > 0x7E for c in user):
        sys.exit("username must be printable ASCII without spaces")

    print(derive_serial(user))


if __name__ == "__main__":
    main()
