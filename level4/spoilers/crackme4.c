/*
 * Crackme ladder - Level 4: anti-debugging
 * Difficulty: 6/10 (Medium)
 *
 * Goal: get "Access granted." while a debugger is attached, and also make a
 * patched copy of the binary that accepts the password without a debugger.
 *
 * The program refuses to run when a tracer (such as GDB or strace) is
 * attached at startup.
 */
#include <stdio.h>
#include <string.h>
#include <sys/ptrace.h>

/* Password bytes, each XORed with 0x6B. */
static const unsigned char secret[] = {
    0x1f, 0x19, 0x5f, 0x08, 0x58, 0x46, 0x06, 0x58, 0x46, 0x5a,
    0x0d, 0x46, 0x12, 0x5b, 0x1e, 0x46, 0x08, 0x5f, 0x05
};

static int check_password(const char *input)
{
    size_t n = sizeof secret;

    if (strlen(input) != n)
        return 0;

    for (size_t i = 0; i < n; i++) {
        if ((unsigned char)(input[i] ^ 0x6B) != secret[i])
            return 0;
    }
    return 1;
}

static int debugger_attached(void)
{
    if (ptrace(PTRACE_TRACEME, 0, NULL, NULL) == -1)
        return 1;
    return 0;
}

int main(void)
{
    char input[64];

    if (debugger_attached()) {
        puts("Debugger detected. Access denied.");
        return 1;
    }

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
