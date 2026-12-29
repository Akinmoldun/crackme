/*
 * Crackme ladder - Level 2: XOR-hidden password
 * Difficulty: 2/10 (Easy)
 *
 * Goal: enter the password that makes the program print "Access granted.".
 * The password is stored XOR-encoded and decoded at runtime.
 */
#include <stdio.h>
#include <string.h>

/* Repeating 4-byte XOR key. */
static const unsigned char key[4] = { 0x37, 0xA9, 0x5C, 0xE1 };

/* Password bytes, each XORed with key[i % 4]. */
static const unsigned char hidden[] = {
    0x4f, 0xc6, 0x2e, 0xcc, 0x5e, 0xda, 0x71, 0x8f, 0x58, 0xdd, 0x71,
    0x84, 0x59, 0xca, 0x2e, 0x98, 0x47, 0xdd, 0x35, 0x8e, 0x59
};

static void decode(char *out, const unsigned char *in, size_t n)
{
    for (size_t i = 0; i < n; i++)
        out[i] = (char)(in[i] ^ key[i % 4]);
    out[n] = '\0';
}

static int check_password(const char *input)
{
    char decoded[sizeof hidden + 1];

    decode(decoded, hidden, sizeof hidden);
    return strcmp(input, decoded) == 0;
}

int main(void)
{
    char input[64];

    printf("Enter password: ");
    fflush(stdout);

    if (fgets(input, sizeof input, stdin) == NULL)
        return 1;

    input[strcspn(input, "\r\n")] = '\0';

    if (check_password(input)) {
        puts("Access granted.");
        return 0;
    }

    puts("Access denied.");
    return 1;
}
