/*
 * Crackme ladder - Level 3: username-based serial
 * Difficulty: 5/10 (Medium)
 *
 * Goal: find a serial that is accepted for a given username, then write a
 * keygen that produces a serial for any accepted username.
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static uint32_t rotl32(uint32_t x, unsigned n)
{
    return (x << n) | (x >> (32 - n));
}

/* Derive the four 16-bit serial groups from the username. */
static void derive_serial(const char *user, uint16_t out[4])
{
    uint32_t a = 0x1234ABCDu;
    uint32_t b = 0x5A5A5A5Au;
    uint32_t i = 0;

    for (const unsigned char *p = (const unsigned char *)user; *p != '\0'; p++, i++) {
        uint32_t c = *p;

        a ^= c;
        a *= 0x01000193u;
        a = rotl32(a, 7);

        b += c * (i + 1);
        b ^= a;
        b *= 0x85EBCA6Bu;
        b = rotl32(b, 11);
    }

    a ^= i * 0x9E3779B9u;
    b += a;
    b ^= b >> 15;
    b *= 0x2C1B3C6Du;
    b ^= b >> 12;
    a ^= b;

    out[0] = (uint16_t)(a >> 16);
    out[1] = (uint16_t)(a & 0xFFFF);
    out[2] = (uint16_t)(b >> 16);
    out[3] = (uint16_t)(b & 0xFFFF);
}

/* Parse "XXXX-XXXX-XXXX-XXXX" (hex digits) into four 16-bit values. */
static int parse_serial(const char *s, uint16_t out[4])
{
    unsigned int v0, v1, v2, v3;

    if (strlen(s) != 19)
        return 0;
    if (s[4] != '-' || s[9] != '-' || s[14] != '-')
        return 0;
    if (sscanf(s, "%4x-%4x-%4x-%4x", &v0, &v1, &v2, &v3) != 4)
        return 0;

    out[0] = (uint16_t)v0;
    out[1] = (uint16_t)v1;
    out[2] = (uint16_t)v2;
    out[3] = (uint16_t)v3;
    return 1;
}

int main(void)
{
    char user[64];
    char serial[64];
    uint16_t entered[4];
    uint16_t expected[4];

    printf("Username: ");
    fflush(stdout);
    if (fgets(user, sizeof user, stdin) == NULL)
        return 1;
    user[strcspn(user, "\r\n")] = '\0';

    size_t n = strlen(user);
    if (n < 3 || n > 16) {
        puts("Username must be 3 to 16 characters long.");
        return 1;
    }
    for (size_t i = 0; i < n; i++) {
        if ((unsigned char)user[i] < 0x21 || (unsigned char)user[i] > 0x7E) {
            puts("Username has invalid characters.");
            return 1;
        }
    }

    printf("Serial: ");
    fflush(stdout);
    if (fgets(serial, sizeof serial, stdin) == NULL)
        return 1;
    serial[strcspn(serial, "\r\n")] = '\0';

    if (!parse_serial(serial, entered)) {
        puts("Access denied.");
        return 1;
    }

    derive_serial(user, expected);

    if (entered[0] == expected[0] && entered[1] == expected[1] &&
        entered[2] == expected[2] && entered[3] == expected[3]) {
        puts("Access granted.");
        return 0;
    }

    puts("Access denied.");
    return 1;
}
