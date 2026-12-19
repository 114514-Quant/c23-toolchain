// p07_bf.c -- a brainfuck interpreter.
// FEATURES: lang.prog.interpreter lang.prog.data-structures lang.stmt.switch
// MODE: run
// EXIT: 0
// ORACLE: any
//
// A classic brainfuck evaluator: an 8-instruction language over a tape of
// cells.  The interpreter pre-compiles every '[' / ']' pair into matching
// jump targets, then runs the program with a data pointer and an
// instruction pointer.  Three programs run in sequence: a two-character
// echo, a four-character printer, and a multiplier that prints the byte 42
// followed by the digits "42".  Output is deterministic; cells wrap at 256.

#include <stdio.h>
#include <string.h>

#define TAPE    64
#define MAXPROG 512

static unsigned char tape[TAPE];
static int           jump[MAXPROG];   /* '[' <-> ']' targets */
static long          steps;           /* total executed instructions */

static void reset(void) {
    memset(tape, 0, sizeof tape);
    memset(jump, 0, sizeof jump);
    steps = 0;
}

/* Pre-scan the program and link every bracket pair.  Returns 0 on a
   balanced program, -1 otherwise. */
static int link_brackets(const char *prog) {
    int stack[128];
    int sp = 0;
    for (int i = 0; prog[i]; i++) {
        switch (prog[i]) {
        case '[':
            if (sp >= 128) return -1;
            stack[sp++] = i;
            break;
        case ']':
            if (sp == 0) return -1;
            jump[i] = stack[--sp];
            jump[stack[sp]] = i;
            break;
        default:
            break;
        }
    }
    return sp == 0 ? 0 : -1;
}

/* Run one program; returns the cell the data pointer rests on. */
static int run(const char *prog) {
    int dp = 0;                        /* data pointer */
    int cell = 0;
    for (int ip = 0; prog[ip]; ip++) {
        steps++;
        switch (prog[ip]) {
        case '+': tape[dp]++; break;
        case '-': tape[dp]--; break;
        case '>': if (dp < TAPE - 1) dp++; break;
        case '<': if (dp > 0) dp--; break;
        case '.':
            putchar(tape[dp]);
            cell = tape[dp];
            break;
        case '[':
            if (tape[dp] == 0) ip = jump[ip];
            break;
        case ']':
            if (tape[dp] != 0) ip = jump[ip];
            break;
        default:                     /* comments and whitespace */
            break;
        }
    }
    return cell;
}

int main(void) {
    static const char *programs[] = {
        /* echo "hi" built from one loop */
        "++++++++++[>+++++++++<-]>++++++++++++++.+.",
        /* print "spww" from a 100-cell */
        "++++++++++[>++++++++++<-]>+++++++++++++++.---.+++++++..",
        /* 7 * 6 = 42: multiply, print the byte, then the digits "42" */
        "+++++++[>++++++<-]>.[-]++++[>+++++++++++++<-]>.--.",
    };
    for (int i = 0; i < (int)(sizeof programs / sizeof programs[0]); i++) {
        reset();
        if (link_brackets(programs[i]) != 0) {
            printf("program %d: unbalanced brackets\n", i);
            continue;
        }
        int last = run(programs[i]);
        printf("| prog %d last cell %d\n", i, last);
    }
    printf("steps %ld\n", steps);
    return 0;
}
