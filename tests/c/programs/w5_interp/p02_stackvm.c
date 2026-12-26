// p02_stackvm.c -- a stack-based virtual machine for a tiny bytecode.
// FEATURES: lang.prog.interpreter lang.prog.data-structures lang.stmt.switch
// MODE: run
// EXIT: 0
// ORACLE: any
//
// The VM has an operand stack, 8 registers, a flat data memory of 32 cells
// and a bytecode program given as a decoded instruction array.  Opcodes:
//   PUSH n  LOAD r  STORE r  GLOAD a  GSTORE a  ADD SUB MUL DIV MOD
//   DUP SWAP DROP  JMP i  JZ i  JNZ i  PRINT  HALT
// The program computes factorials and a Fibonacci sequence with a loop,
// printing each result; a trace of the final stack/memory state follows.

#include <stdio.h>

typedef enum { OP_PUSH, OP_LOAD, OP_STORE, OP_GLOAD, OP_GSTORE,
               OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
               OP_DUP, OP_SWAP, OP_DROP, OP_JMP, OP_JZ, OP_JNZ,
               OP_PRINT, OP_HALT } Op;

typedef struct { Op op; long arg; } Insn;

enum { NREG = 8, NMEM = 32, STACK_MAX = 64 };

typedef struct {
    Insn *code;
    int code_len;
    long stack[STACK_MAX];
    int sp;
    long reg[NREG];
    long mem[NMEM];
    int pc;
    int halted;
    int error;
} Vm;

static void vm_init(Vm *v, Insn *code, int len) {
    v->code = code;
    v->code_len = len;
    v->sp = 0;
    v->pc = 0;
    v->halted = 0;
    v->error = 0;
    for (int i = 0; i < NREG; i++) v->reg[i] = 0;
    for (int i = 0; i < NMEM; i++) v->mem[i] = 0;
}

static void push(Vm *v, long x) {
    if (v->sp >= STACK_MAX) { v->error = 1; v->halted = 1; return; }
    v->stack[v->sp++] = x;
}

static long pop(Vm *v) {
    if (v->sp <= 0) { v->error = 2; v->halted = 1; return 0; }
    return v->stack[--v->sp];
}

static void vm_run(Vm *v, int trace_limit) {
    int steps = 0;
    while (!v->halted && steps < trace_limit) {
        steps++;
        if (v->pc < 0 || v->pc >= v->code_len) { v->error = 3; break; }
        Insn *in = &v->code[v->pc];
        switch (in->op) {
        case OP_PUSH: push(v, in->arg); v->pc++; break;
        case OP_LOAD:
            if (in->arg < 0 || in->arg >= NREG) { v->error = 4; v->halted = 1; break; }
            push(v, v->reg[in->arg]); v->pc++; break;
        case OP_STORE:
            if (in->arg < 0 || in->arg >= NREG) { v->error = 4; v->halted = 1; break; }
            v->reg[in->arg] = pop(v); v->pc++; break;
        case OP_GLOAD:
            if (in->arg < 0 || in->arg >= NMEM) { v->error = 5; v->halted = 1; break; }
            push(v, v->mem[in->arg]); v->pc++; break;
        case OP_GSTORE:
            if (in->arg < 0 || in->arg >= NMEM) { v->error = 5; v->halted = 1; break; }
            v->mem[in->arg] = pop(v); v->pc++; break;
        case OP_ADD: { long b = pop(v), a = pop(v); push(v, a + b); v->pc++; } break;
        case OP_SUB: { long b = pop(v), a = pop(v); push(v, a - b); v->pc++; } break;
        case OP_MUL: { long b = pop(v), a = pop(v); push(v, a * b); v->pc++; } break;
        case OP_DIV: {
            long b = pop(v), a = pop(v);
            if (b == 0) { v->error = 6; v->halted = 1; break; }
            push(v, a / b); v->pc++;
        } break;
        case OP_MOD: {
            long b = pop(v), a = pop(v);
            if (b == 0) { v->error = 6; v->halted = 1; break; }
            push(v, a % b); v->pc++;
        } break;
        case OP_DUP: { long a = pop(v); push(v, a); push(v, a); v->pc++; } break;
        case OP_SWAP: {
            long b = pop(v), a = pop(v);
            push(v, b); push(v, a); v->pc++;
        } break;
        case OP_DROP: pop(v); v->pc++; break;
        case OP_JMP: v->pc = (int)in->arg; break;
        case OP_JZ: { long a = pop(v); v->pc = (a == 0) ? (int)in->arg : v->pc + 1; } break;
        case OP_JNZ: { long a = pop(v); v->pc = (a != 0) ? (int)in->arg : v->pc + 1; } break;
        case OP_PRINT: printf("%ld\n", pop(v)); v->pc++; break;
        case OP_HALT: v->halted = 1; break;
        default: v->error = 7; v->halted = 1; break;
        }
        if (v->error) break;
    }
    if (!v->halted && steps >= trace_limit) v->error = 8;
}

/* factorials 1!..6! computed in a loop, then fib 0..10 via memory cells */
int main(void) {
    /* R0 = counter, R1 = accumulator; prints 1! .. 5! */
    Insn fact[] = {
        { OP_PUSH, 1 }, { OP_STORE, 0 },            /*  0: r0 = 1 */
        { OP_PUSH, 1 }, { OP_STORE, 1 },            /*  2: r1 = 1 */
        { OP_LOAD, 0 }, { OP_LOAD, 1 }, { OP_MUL }, /*  4: push r0*r1 */
        { OP_STORE, 1 },                            /*  7: r1 = r0*r1 */
        { OP_LOAD, 1 }, { OP_PRINT },               /*  8: print r1 */
        { OP_LOAD, 0 }, { OP_PUSH, 1 }, { OP_ADD }, { OP_STORE, 0 }, /* 10: r0++ */
        { OP_LOAD, 0 }, { OP_PUSH, 6 }, { OP_SUB }, /* 14: push r0-6 */
        { OP_JZ, 19 },                              /* 17: exit when r0 == 6 */
        { OP_JMP, 4 },                              /* 18: */
        { OP_HALT, 0 },                             /* 19: */
    };
    /* mem[0]=a=0, mem[1]=b=1; print a; (a,b) = (b, a+b) ten times */
    Insn fib[] = {
        { OP_PUSH, 0 }, { OP_GSTORE, 0 },           /*  0: mem0 = 0 */
        { OP_PUSH, 1 }, { OP_GSTORE, 1 },           /*  2: mem1 = 1 */
        { OP_PUSH, 10 }, { OP_STORE, 2 },           /*  4: r2 = 10 (remaining) */
        /* LOOP (pc 6): */
        { OP_GLOAD, 0 }, { OP_PRINT },              /*  6: print a */
        { OP_GLOAD, 0 }, { OP_GLOAD, 1 }, { OP_ADD }, /* 8: push a+b */
        { OP_GLOAD, 1 }, { OP_GSTORE, 0 },          /* 11: a = b */
        { OP_GSTORE, 1 },                           /* 13: b = a+b */
        { OP_LOAD, 2 }, { OP_PUSH, 1 }, { OP_SUB }, { OP_DUP }, { OP_STORE, 2 },
        { OP_JNZ, 6 },                              /* loop while r2 != 0 */
        { OP_HALT, 0 },
    };
    Vm v;
    vm_init(&v, fact, (int)(sizeof(fact) / sizeof(fact[0])));
    vm_run(&v, 10000);
    printf("err %d sp %d\n", v.error, v.sp);
    vm_init(&v, fib, (int)(sizeof(fib) / sizeof(fib[0])));
    vm_run(&v, 10000);
    printf("err %d sp %d\n", v.error, v.sp);
    /* error case: division by zero */
    Insn bad[] = { { OP_PUSH, 5 }, { OP_PUSH, 0 }, { OP_DIV }, { OP_PRINT }, { OP_HALT, 0 } };
    vm_init(&v, bad, 5);
    vm_run(&v, 100);
    printf("err %d\n", v.error);
    /* error case: stack underflow */
    Insn bad2[] = { { OP_ADD }, { OP_HALT, 0 } };
    vm_init(&v, bad2, 2);
    vm_run(&v, 100);
    printf("err %d\n", v.error);
    return 0;
}
