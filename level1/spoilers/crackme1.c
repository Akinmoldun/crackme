/*
 * Crackme ladder - Level 1: plaintext password
 * Difficulty: 1/10 (Beginner)
 *
 * Goal: enter the password that makes the program print "Access granted.".
 */
#include <stdio.h>
#include <string.h>

static int check_password(const char *input)
{
    return strcmp(input, "blueberry-pancakes-42") == 0;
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
