// FEATURES: lang.decl.struct lang.decl.func-ptr lang.decl.enum lang.decl.typedef
// FEATURES: lang.func.func-pointer-call lang.init.array lang.init.designated
// FEATURES: lang.stmt.switch lang.expr.arith lang.expr.bitwise lang.stmt.while
// MODE: run
// EXIT: 0
// ORACLE: any
/* A tiny stack virtual machine: instructions are {opcode, arg} structs, the
 * opcode handlers live in a function-pointer table indexed by opcode, and
 * the VM state (stack, locals, halt flag) is one struct. Runs two programs:
 * fibonacci and a gcd, printing a bounded execution trace. */
#include <stdio.h>

typedef enum {
  OP_PUSH, OP_DUP, OP_DROP, OP_LOAD, OP_STORE,
  OP_ADD, OP_SUB, OP_MUL, OP_MOD,
  OP_JMP, OP_JZ, OP_JNZ, OP_LT, OP_HALT, OP_COUNT
} Op;

typedef struct { Op op; int arg; } Insn;

typedef struct {
  long stack[64];
  int sp;
  long locals[8];
  int pc;
  int halted;
  int steps;
} Vm;

typedef int (*Handler)(Vm *, int arg);

static void push(Vm *v, long x) {
  if (v->sp < 64) v->stack[v->sp++] = x;
}

static long pop(Vm *v) {
  return v->sp > 0 ? v->stack[--v->sp] : 0;
}

static int h_push(Vm *v, int arg) { push(v, arg); return 1; }
static int h_dup(Vm *v, int arg)  { (void)arg; long x = pop(v); push(v, x); push(v, x); return 1; }
static int h_drop(Vm *v, int arg) { (void)arg; pop(v); return 1; }
static int h_load(Vm *v, int arg) { push(v, v->locals[arg]); return 1; }
static int h_store(Vm *v, int arg){ v->locals[arg] = pop(v); return 1; }
static int h_add(Vm *v, int arg)  { (void)arg; long b = pop(v), a = pop(v); push(v, a + b); return 1; }
static int h_sub(Vm *v, int arg)  { (void)arg; long b = pop(v), a = pop(v); push(v, a - b); return 1; }
static int h_mul(Vm *v, int arg)  { (void)arg; long b = pop(v), a = pop(v); push(v, a * b); return 1; }
static int h_mod(Vm *v, int arg)  { (void)arg; long b = pop(v), a = pop(v); push(v, b ? a % b : 0); return 1; }
static int h_jmp(Vm *v, int arg)  { v->pc = arg; return 0; }
static int h_jz(Vm *v, int arg)   { if (pop(v) == 0) { v->pc = arg; return 0; } return 1; }
static int h_jnz(Vm *v, int arg)  { if (pop(v) != 0) { v->pc = arg; return 0; } return 1; }
static int h_lt(Vm *v, int arg)   { (void)arg; long b = pop(v), a = pop(v); push(v, a < b); return 1; }
static int h_halt(Vm *v, int arg) { (void)arg; v->halted = 1; return 0; }

static const Handler HANDLERS[OP_COUNT] = {
    [OP_PUSH] = h_push, [OP_DUP] = h_dup, [OP_DROP] = h_drop,
    [OP_LOAD] = h_load, [OP_STORE] = h_store, [OP_ADD] = h_add,
    [OP_SUB] = h_sub,   [OP_MUL] = h_mul, [OP_MOD] = h_mod,
    [OP_JMP] = h_jmp,   [OP_JZ] = h_jz,   [OP_JNZ] = h_jnz,
    [OP_LT] = h_lt,     [OP_HALT] = h_halt,
};

static const char *OP_NAMES[OP_COUNT] = {
    "push", "dup", "drop", "load", "store", "add", "sub", "mul",
    "mod", "jmp", "jz", "jnz", "lt", "halt"
};

/* fib(n) by iteration: local0=n, local1=a, local2=b, local3=t */
static const Insn FIB[] = {
    {OP_LOAD, 0}, {OP_PUSH, 1}, {OP_LT, 0}, {OP_JNZ, 17},
    {OP_LOAD, 1}, {OP_LOAD, 2}, {OP_ADD, 0}, {OP_STORE, 3},
    {OP_LOAD, 2}, {OP_STORE, 1}, {OP_LOAD, 3}, {OP_STORE, 2},
    {OP_LOAD, 0}, {OP_PUSH, 1}, {OP_SUB, 0}, {OP_STORE, 0},
    {OP_JMP, 0}, {OP_LOAD, 1}, {OP_HALT, 0},
};

/* gcd(a,b): local0=a, local1=b, local2=t */
static const Insn GCD[] = {
    {OP_LOAD, 1}, {OP_JZ, 11},
    {OP_LOAD, 0}, {OP_LOAD, 1}, {OP_MOD, 0}, {OP_STORE, 2},
    {OP_LOAD, 1}, {OP_STORE, 0}, {OP_LOAD, 2}, {OP_STORE, 1},
    {OP_JMP, 0}, {OP_LOAD, 0}, {OP_HALT, 0},
};

static long run(const char *name, const Insn *code, int n, long a0, long b0) {
  Vm v;
  for (int i = 0; i < 64; i++) v.stack[i] = 0;
  for (int i = 0; i < 8; i++) v.locals[i] = 0;
  v.sp = 0; v.pc = 0; v.halted = 0; v.steps = 0;
  v.locals[0] = a0;
  v.locals[1] = b0;

  printf("== run %s ==\n", name);
  while (!v.halted && v.steps < 300) {
    const Insn *ins = &code[v.pc];
    int old_pc = v.pc;
    v.pc++;
    HANDLERS[ins->op](&v, ins->arg);
    v.steps++;
    printf("  %02d %-5s arg=%-3d sp=%d top=%ld\n",
           old_pc, OP_NAMES[ins->op], ins->arg, v.sp,
           v.sp > 0 ? v.stack[v.sp - 1] : 0L);
  }
  printf("  halted=%d steps=%d result=%ld\n", v.halted, v.steps,
         v.sp > 0 ? v.stack[v.sp - 1] : -1L);
  return v.sp > 0 ? v.stack[v.sp - 1] : -1;
}

int main(void) {
  long f7 = run("fib", FIB, (int)(sizeof FIB / sizeof FIB[0]), 7, 1);
  long g = run("gcd", GCD, (int)(sizeof GCD / sizeof GCD[0]), 252, 105);
  printf("fib(7)=%ld gcd(252,105)=%ld\n", f7, g);
  printf("opnames=%d handlers=%zu insn_fib=%zu insn_gcd=%zu\n",
         OP_COUNT, sizeof HANDLERS / sizeof HANDLERS[0],
         sizeof FIB / sizeof FIB[0], sizeof GCD / sizeof GCD[0]);
  return 0;
}
