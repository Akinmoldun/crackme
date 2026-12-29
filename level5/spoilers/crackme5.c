/*
 * Crackme ladder - Level 5: mini virtual machine
 * Difficulty: 8/10 (Hard)
 *
 * The password check is not written in C. It runs as bytecode on the small
 * register machine below. See bytecode.h for the program.
 */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "bytecode.h"

#define VM_REGS 4
#define VM_MAX_STEPS 10000

/*
 * Instruction format: 4 bytes = opcode, a, b, c.
 * 16-bit immediates and addresses are little-endian in bytes b and c.
 *
 * 0x01 MOVI   rA, imm16      rA = imm16
 * 0x02 LEN    rA             rA = length of the input
 * 0x03 LOADB  rA, offset16   rA = input[offset], or 0 when out of range
 * 0x04 XORI   rA, imm8       rA ^= imm8
 * 0x05 ADDI   rA, imm8       rA = (rA + imm8) & 0xFF
 * 0x06 XOR    rA, rB         rA ^= rB
 * 0x07 CMPI   rA, imm8       zero flag = (rA == imm8)
 * 0x08 JMP    addr16         pc = addr
 * 0x09 JZ     addr16         if zero flag: pc = addr
 * 0x0A JNZ    addr16         if not zero flag: pc = addr
 * 0x0B ACCEPT                input accepted, stop
 * 0x0C REJECT                input rejected, stop
 */
static int vm_run(const char *input)
{
    uint32_t r[VM_REGS] = { 0, 0, 0, 0 };
    size_t inlen = strlen(input);
    int zero_flag = 0;
    int pc = 0;
    int step = 0;
    int ninstr = (int)(sizeof code / 4);

    while (pc >= 0 && pc < ninstr && step++ < VM_MAX_STEPS) {
        const unsigned char *in = &code[pc * 4];
        unsigned op = in[0];
        unsigned a = in[1];
        unsigned lo = in[2];
        unsigned hi = in[3];
        uint32_t imm16 = (uint32_t)lo | ((uint32_t)hi << 8);

        switch (op) {
        case 0x01: /* MOVI */
            r[a & 3] = imm16;
            pc++;
            break;
        case 0x02: /* LEN */
            r[a & 3] = (uint32_t)inlen;
            pc++;
            break;
        case 0x03: /* LOADB */
            if (imm16 < inlen)
                r[a & 3] = (unsigned char)input[imm16];
            else
                r[a & 3] = 0;
            pc++;
            break;
        case 0x04: /* XORI */
            r[a & 3] ^= (uint32_t)lo;
            pc++;
            break;
        case 0x05: /* ADDI */
            r[a & 3] = (r[a & 3] + (uint32_t)lo) & 0xFFu;
            pc++;
            break;
        case 0x06: /* XOR */
            r[a & 3] ^= r[lo & 3];
            pc++;
            break;
        case 0x07: /* CMPI */
            zero_flag = (r[a & 3] == (uint32_t)lo);
            pc++;
            break;
        case 0x08: /* JMP */
            pc = (int)imm16;
            break;
        case 0x09: /* JZ */
            pc = zero_flag ? (int)imm16 : pc + 1;
            break;
        case 0x0A: /* JNZ */
            pc = zero_flag ? pc + 1 : (int)imm16;
            break;
        case 0x0B: /* ACCEPT */
            return 1;
        case 0x0C: /* REJECT */
            return 0;
        default:
            return 0;
        }
    }
    return 0;
}

int main(void)
{
    char input[128];

    printf("Enter password: ");
    fflush(stdout);

    if (fgets(input, sizeof input, stdin) == NULL)
        return 1;

    input[strcspn(input, "\r\n")] = '\0';

    if (vm_run(input)) {
        puts("Access granted.");
        return 0;
    }

    puts("Access denied.");
    return 1;
}
