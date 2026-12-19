// FEATURES: lang.prog.interpreter lang.prog.text lang.stmt.break-continue
// MODE: run
// EXIT: 0
// STDIN: t12_bfio.in
// ORACLE: none
// Brainfuck echo: the first input line is the program ",[.,]" which echoes
// every following input byte until end of input (',' yields 0 at EOF).
#include <stdio.h>

#define CELLS 30000

int main(void) {
    static unsigned char tape[CELLS];
    static char prog[4096];
    static long jump[4096];
    size_t plen = 0, ip;
    long p = 0;
    int c, err = 0;

    for (;;) {
        c = getchar();
        if (c == EOF || c == '\n') break;
        if (plen + 1 < sizeof prog) prog[plen++] = (char)c;
    }

    /* bracket matching */
    {
        static long stack[4096];
        size_t sp = 0, i;
        for (i = 0; i < plen; i++) {
            if (prog[i] == '[') stack[sp] = (long)i, sp++;
            else if (prog[i] == ']') {
                if (sp == 0) { err = 1; break; }
                sp--;
                jump[i] = stack[sp];
                jump[stack[sp]] = (long)i;
            }
        }
        if (sp != 0) err = 1;
    }

    ip = 0;
    while (ip < plen && !err) {
        switch (prog[ip]) {
        case '+': tape[p]++; break;
        case '-': tape[p]--; break;
        case '.': putchar(tape[p]); break;
        case ',': {
            int ch = getchar();
            tape[p] = (unsigned char)(ch == EOF ? 0 : ch);
            break;
        }
        case '>': if (++p >= CELLS) err = 1; break;
        case '<': if (--p < 0) err = 1; break;
        case '[': if (tape[p] == 0) ip = (size_t)jump[ip]; break;
        case ']': if (tape[p] != 0) ip = (size_t)jump[ip]; break;
        default: break;
        }
        ip++;
    }
    if (err) { puts("ERR"); return 1; }
    return 0;
}
