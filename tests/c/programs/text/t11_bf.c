// FEATURES: lang.prog.interpreter lang.decl.array-declarator lang.stmt.switch
// MODE: run
// EXIT: 0
// STDIN: t11_bf.in
// ORACLE: none
// Brainfuck interpreter. The FIRST line of stdin is the program; every byte
// after the first newline is the input consumed by ','. 30000 unsigned char
// cells with wraparound; ',' returns 0 at end of input; any character other
// than the eight commands is ignored. Unmatched brackets or a tape pointer
// leaving the tape print "ERR" and exit 1. The program here prints the
// classic "Hello World!".
#include <stdio.h>

#define CELLS 30000

int main(void) {
    static char prog[65536];
    static unsigned char tape[CELLS];
    static long jump[65536];
    size_t plen = 0, ip;
    long p = 0;
    int c, err = 0;

    /* read program = first line */
    for (;;) {
        c = getchar();
        if (c == EOF || c == '\n') break;
        if (plen + 1 < sizeof prog) prog[plen++] = (char)c;
    }

    /* bracket matching table (iterative, stack via jump[] sign trick) */
    {
        static long stackpos[65536];
        size_t sp = 0, i;
        for (i = 0; i < plen; i++) {
            if (prog[i] == '[') stackpos[sp++] = (long)i;
            else if (prog[i] == ']') {
                if (sp == 0) { err = 1; break; }
                {
                    long j = stackpos[--sp];
                    jump[i] = j;
                    jump[j] = (long)i;
                }
            }
        }
        if (sp != 0) err = 1;
    }

    /* run; the remaining stdin bytes are the ',' input */
    ip = 0;
    while (ip < plen && !err) {
        switch (prog[ip]) {
        case '+': tape[p]++; break;
        case '-': tape[p]--; break;
        case '>': if (++p >= CELLS) err = 1; break;
        case '<': if (--p < 0) err = 1; break;
        case '.': putchar(tape[p]); break;
        case ',': {
            int ch = getchar();
            tape[p] = (unsigned char)(ch == EOF ? 0 : ch);
            break;
        }
        case '[':
            if (tape[p] == 0) ip = (size_t)jump[ip];
            break;
        case ']':
            if (tape[p] != 0) ip = (size_t)jump[ip];
            break;
        default: break;
        }
        ip++;
    }
    if (err) { printf("ERR\n"); return 1; }
    return 0;
}
