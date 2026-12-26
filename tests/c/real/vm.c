// FEATURES: lang.prog.interpreter lang.func.recursion lang.decl.struct lang.stmt.switch lang.init.designated
// A register-free stack virtual machine: 23 opcodes, a data stack, a return
// stack for CALL/RET, 64K words of flat memory and a step budget.  Six
// hand-assembled programs (iterative factorial, recursive fibonacci, Euclid
// gcd, in-place array reversal, Collatz step counting and a sum of squares)
// run on the VM and their printed output is compared against the results
// fixed by the programs' semantics.  Exit status is 0 only when every
// program produces the expected output.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

enum {
  OP_PUSH, OP_LOAD, OP_STORE, OP_LOADI, OP_STOREI,
  OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
  OP_DUP, OP_DROP, OP_SWAP,
  OP_JMP, OP_JZ, OP_JNZ, OP_CALL, OP_RET,
  OP_LT, OP_GT, OP_EQ, OP_PRINT, OP_HALT
};

typedef struct {
  int op;
  long arg;
} instr;

#define VM_STEPS_MAX 200000000L
#define VM_STACK_MAX 4096

typedef struct {
  instr code[512];
  int ncode;
  long mem[65536];
  long stack[VM_STACK_MAX];
  int sp;
  int rstack[1024];
  int rsp;
  int pc;
  long steps;
  int halted;
  char out[8192];
  int outlen;
  const char *trap;
} vm;

static vm P;
static int failures;

static void vm_init(vm *v) {
  memset(v, 0, sizeof *v);
}

static void emit(vm *v, int op, long arg) {
  v->code[v->ncode].op = op;
  v->code[v->ncode].arg = arg;
  v->ncode++;
}

static int here(const vm *v) {
  return v->ncode;
}

static void patch(vm *v, int at, int target) {
  v->code[at].arg = target;
}

static void vm_run(vm *v) {
  v->sp = 0;
  v->rsp = 0;
  v->pc = 0;
  v->steps = 0;
  v->halted = 0;
  v->out[0] = 0;
  v->outlen = 0;
  v->trap = 0;
  while (!v->halted && !v->trap) {
    switch (v->code[v->pc].op) {
    case OP_PUSH:
      v->stack[v->sp++] = v->code[v->pc].arg;
      v->pc++;
      break;
    case OP_LOAD:
      v->stack[v->sp++] = v->mem[v->code[v->pc].arg];
      v->pc++;
      break;
    case OP_STORE:
      v->mem[v->code[v->pc].arg] = v->stack[--v->sp];
      v->pc++;
      break;
    case OP_LOADI:
      v->stack[v->sp++] = v->mem[v->stack[--v->sp]];
      v->pc++;
      break;
    case OP_STOREI: {
      long val = v->stack[--v->sp];
      long addr = v->stack[--v->sp];
      v->mem[addr] = val;
      v->pc++;
      break;
    }
    case OP_ADD:
      v->stack[v->sp - 2] += v->stack[v->sp - 1];
      v->sp--;
      v->pc++;
      break;
    case OP_SUB:
      v->stack[v->sp - 2] -= v->stack[v->sp - 1];
      v->sp--;
      v->pc++;
      break;
    case OP_MUL:
      v->stack[v->sp - 2] *= v->stack[v->sp - 1];
      v->sp--;
      v->pc++;
      break;
    case OP_DIV:
      if (v->stack[v->sp - 1] == 0) {
        v->trap = "division by zero";
      } else {
        v->stack[v->sp - 2] /= v->stack[v->sp - 1];
        v->sp--;
        v->pc++;
      }
      break;
    case OP_MOD:
      if (v->stack[v->sp - 1] == 0) {
        v->trap = "division by zero";
      } else {
        v->stack[v->sp - 2] %= v->stack[v->sp - 1];
        v->sp--;
        v->pc++;
      }
      break;
    case OP_DUP:
      v->stack[v->sp] = v->stack[v->sp - 1];
      v->sp++;
      v->pc++;
      break;
    case OP_DROP:
      v->sp--;
      v->pc++;
      break;
    case OP_SWAP: {
      long t = v->stack[v->sp - 1];
      v->stack[v->sp - 1] = v->stack[v->sp - 2];
      v->stack[v->sp - 2] = t;
      v->pc++;
      break;
    }
    case OP_JMP:
      v->pc = (int)v->code[v->pc].arg;
      break;
    case OP_JZ:
      if (v->stack[--v->sp] == 0)
        v->pc = (int)v->code[v->pc].arg;
      else
        v->pc++;
      break;
    case OP_JNZ:
      if (v->stack[--v->sp] != 0)
        v->pc = (int)v->code[v->pc].arg;
      else
        v->pc++;
      break;
    case OP_CALL:
      v->rstack[v->rsp++] = v->pc + 1;
      v->pc = (int)v->code[v->pc].arg;
      break;
    case OP_RET:
      v->pc = v->rstack[--v->rsp];
      break;
    case OP_LT: {
      long b = v->stack[--v->sp];
      v->stack[v->sp - 1] = v->stack[v->sp - 1] < b;
      v->pc++;
      break;
    }
    case OP_GT: {
      long b = v->stack[--v->sp];
      v->stack[v->sp - 1] = v->stack[v->sp - 1] > b;
      v->pc++;
      break;
    }
    case OP_EQ: {
      long b = v->stack[--v->sp];
      v->stack[v->sp - 1] = v->stack[v->sp - 1] == b;
      v->pc++;
      break;
    }
    case OP_PRINT: {
      long x = v->stack[--v->sp];
      long u = x < 0 ? -x : x;
      char tmp[24];
      int m = 0, i;
      if (x < 0)
        v->out[v->outlen++] = '-';
      if (u == 0)
        tmp[m++] = '0';
      while (u > 0) {
        tmp[m++] = (char)('0' + (int)(u % 10));
        u /= 10;
      }
      for (i = m - 1; i >= 0; i--)
        v->out[v->outlen++] = tmp[i];
      v->out[v->outlen++] = '\n';
      v->pc++;
      break;
    }
    case OP_HALT:
      v->halted = 1;
      break;
    default:
      v->trap = "unknown opcode";
      break;
    }
    if (v->trap)
      break;
    if (v->pc < 0 || v->pc >= v->ncode) {
      v->trap = "pc out of range";
      break;
    }
    if (v->sp < 0 || v->sp >= VM_STACK_MAX) {
      v->trap = "stack pointer out of range";
      break;
    }
    if (++v->steps > VM_STEPS_MAX) {
      v->trap = "step budget exhausted";
      break;
    }
  }
  v->out[v->outlen] = 0;
}

static void run_case(const char *name, void (*build)(vm *),
                     const char *want) {
  vm v;
  vm_init(&v);
  build(&v);
  vm_run(&v);
  if (v.trap) {
    printf("%-10s TRAP: %s\n", name, v.trap);
    failures++;
  } else if (strcmp(v.out, want) != 0) {
    printf("%-10s FAIL: got \"%s\", want \"%s\"\n", name, v.out, want);
    failures++;
  } else {
    printf("%-10s ok  (%ld steps)\n", name, v.steps);
  }
}

/* ---- programs ---- */

/* factorial of 10, iterative: mem[0]=n, mem[1]=acc */
static void build_fact(vm *v) {
  int loop, jz_exit;
  emit(v, OP_PUSH, 10);
  emit(v, OP_STORE, 0);
  emit(v, OP_PUSH, 1);
  emit(v, OP_STORE, 1);
  loop = here(v);
  emit(v, OP_LOAD, 0);
  jz_exit = here(v);
  emit(v, OP_JZ, 0);
  emit(v, OP_LOAD, 1);
  emit(v, OP_LOAD, 0);
  emit(v, OP_MUL, 0);
  emit(v, OP_STORE, 1);
  emit(v, OP_LOAD, 0);
  emit(v, OP_PUSH, 1);
  emit(v, OP_SUB, 0);
  emit(v, OP_STORE, 0);
  emit(v, OP_JMP, loop);
  patch(v, jz_exit, here(v));
  emit(v, OP_LOAD, 1);
  emit(v, OP_PRINT, 0);
  emit(v, OP_HALT, 0);
}

/* recursive fibonacci: fib(25) with the argument kept on the data stack */
static void build_fib(vm *v) {
  int fib, jz_rec, call1;
  emit(v, OP_PUSH, 25);
  call1 = here(v);
  emit(v, OP_CALL, 0);
  emit(v, OP_PRINT, 0);
  emit(v, OP_HALT, 0);
  fib = here(v);
  patch(v, call1, fib);
  /* fib(n): n < 2 returns n */
  emit(v, OP_DUP, 0);
  emit(v, OP_PUSH, 2);
  emit(v, OP_LT, 0);
  jz_rec = here(v);
  emit(v, OP_JZ, 0);
  emit(v, OP_RET, 0);
  patch(v, jz_rec, here(v));
  /* recursive: fib(n-1) + fib(n-2), n stays below the calls */
  emit(v, OP_DUP, 0);
  emit(v, OP_PUSH, 1);
  emit(v, OP_SUB, 0);
  emit(v, OP_CALL, fib);
  emit(v, OP_SWAP, 0);
  emit(v, OP_PUSH, 2);
  emit(v, OP_SUB, 0);
  emit(v, OP_CALL, fib);
  emit(v, OP_ADD, 0);
  emit(v, OP_RET, 0);
}

/* Euclid gcd(1071, 462) on memory cells: mem[0]=a, mem[1]=b, mem[2]=t */
static void build_gcd(vm *v) {
  int loop, jz_done;
  emit(v, OP_PUSH, 1071);
  emit(v, OP_STORE, 0);
  emit(v, OP_PUSH, 462);
  emit(v, OP_STORE, 1);
  loop = here(v);
  emit(v, OP_LOAD, 1);
  jz_done = here(v);
  emit(v, OP_JZ, 0);
  emit(v, OP_LOAD, 0);
  emit(v, OP_LOAD, 1);
  emit(v, OP_MOD, 0);
  emit(v, OP_STORE, 2);
  emit(v, OP_LOAD, 1);
  emit(v, OP_STORE, 0);
  emit(v, OP_LOAD, 2);
  emit(v, OP_STORE, 1);
  emit(v, OP_JMP, loop);
  patch(v, jz_done, here(v));
  emit(v, OP_LOAD, 0);
  emit(v, OP_PRINT, 0);
  emit(v, OP_HALT, 0);
}

/* reverse a 10-element array in place, then print it */
static void build_reverse(vm *v) {
  int i, loop, jz_print, ploop, jz_halt;
  for (i = 0; i < 10; i++) {
    emit(v, OP_PUSH, i);
    emit(v, OP_STORE, 100 + i);
  }
  emit(v, OP_PUSH, 0);
  emit(v, OP_STORE, 0);
  loop = here(v);
  emit(v, OP_LOAD, 0);
  emit(v, OP_PUSH, 5);
  emit(v, OP_LT, 0);
  jz_print = here(v);
  emit(v, OP_JZ, 0);
  /* t = mem[100+i] */
  emit(v, OP_LOAD, 0);
  emit(v, OP_PUSH, 100);
  emit(v, OP_ADD, 0);
  emit(v, OP_LOADI, 0);
  emit(v, OP_STORE, 2);
  /* mem[100+i] = mem[109-i] */
  emit(v, OP_LOAD, 0);
  emit(v, OP_PUSH, 100);
  emit(v, OP_ADD, 0);
  emit(v, OP_PUSH, 109);
  emit(v, OP_LOAD, 0);
  emit(v, OP_SUB, 0);
  emit(v, OP_LOADI, 0);
  emit(v, OP_STOREI, 0);
  /* mem[109-i] = t */
  emit(v, OP_PUSH, 109);
  emit(v, OP_LOAD, 0);
  emit(v, OP_SUB, 0);
  emit(v, OP_LOAD, 2);
  emit(v, OP_STOREI, 0);
  /* i++ */
  emit(v, OP_LOAD, 0);
  emit(v, OP_PUSH, 1);
  emit(v, OP_ADD, 0);
  emit(v, OP_STORE, 0);
  emit(v, OP_JMP, loop);
  patch(v, jz_print, here(v));
  /* print mem[100+k] for k = 0..9 */
  emit(v, OP_PUSH, 0);
  emit(v, OP_STORE, 5);
  ploop = here(v);
  emit(v, OP_LOAD, 5);
  emit(v, OP_PUSH, 10);
  emit(v, OP_LT, 0);
  emit(v, OP_JZ, 0);
  jz_halt = here(v) - 1;
  emit(v, OP_LOAD, 5);
  emit(v, OP_PUSH, 100);
  emit(v, OP_ADD, 0);
  emit(v, OP_LOADI, 0);
  emit(v, OP_PRINT, 0);
  emit(v, OP_LOAD, 5);
  emit(v, OP_PUSH, 1);
  emit(v, OP_ADD, 0);
  emit(v, OP_STORE, 5);
  emit(v, OP_JMP, ploop);
  patch(v, jz_halt, here(v));
  emit(v, OP_HALT, 0);
}

/* collatz(27): count the steps down to 1; mem[0]=n, mem[1]=count */
static void build_collatz(vm *v) {
  int loop, jz_done, jz_even, jmp_incr;
  emit(v, OP_PUSH, 27);
  emit(v, OP_STORE, 0);
  emit(v, OP_PUSH, 0);
  emit(v, OP_STORE, 1);
  loop = here(v);
  /* if n == 1, done */
  emit(v, OP_LOAD, 0);
  emit(v, OP_PUSH, 1);
  emit(v, OP_SUB, 0);
  jz_done = here(v);
  emit(v, OP_JZ, 0);
  /* even/odd test: n % 2 */
  emit(v, OP_LOAD, 0);
  emit(v, OP_PUSH, 2);
  emit(v, OP_MOD, 0);
  jz_even = here(v);
  emit(v, OP_JZ, 0);
  /* odd: n = 3n + 1 */
  emit(v, OP_LOAD, 0);
  emit(v, OP_PUSH, 3);
  emit(v, OP_MUL, 0);
  emit(v, OP_PUSH, 1);
  emit(v, OP_ADD, 0);
  emit(v, OP_STORE, 0);
  jmp_incr = here(v);
  emit(v, OP_JMP, 0);
  /* even: n = n / 2 */
  patch(v, jz_even, here(v));
  emit(v, OP_LOAD, 0);
  emit(v, OP_PUSH, 2);
  emit(v, OP_DIV, 0);
  emit(v, OP_STORE, 0);
  /* incr: count++ */
  patch(v, jmp_incr, here(v));
  emit(v, OP_LOAD, 1);
  emit(v, OP_PUSH, 1);
  emit(v, OP_ADD, 0);
  emit(v, OP_STORE, 1);
  emit(v, OP_JMP, loop);
  /* done: print count */
  patch(v, jz_done, here(v));
  emit(v, OP_LOAD, 1);
  emit(v, OP_PRINT, 0);
  emit(v, OP_HALT, 0);
}

/* sum of squares 1..100 = 338350; mem[0]=i, mem[1]=acc */
static void build_sumsq(vm *v) {
  int loop, jz_done;
  emit(v, OP_PUSH, 100);
  emit(v, OP_STORE, 0);
  emit(v, OP_PUSH, 0);
  emit(v, OP_STORE, 1);
  loop = here(v);
  emit(v, OP_LOAD, 0);
  jz_done = here(v);
  emit(v, OP_JZ, 0);
  /* acc += i * i */
  emit(v, OP_LOAD, 1);
  emit(v, OP_LOAD, 0);
  emit(v, OP_LOAD, 0);
  emit(v, OP_MUL, 0);
  emit(v, OP_ADD, 0);
  emit(v, OP_STORE, 1);
  /* i-- */
  emit(v, OP_LOAD, 0);
  emit(v, OP_PUSH, 1);
  emit(v, OP_SUB, 0);
  emit(v, OP_STORE, 0);
  emit(v, OP_JMP, loop);
  patch(v, jz_done, here(v));
  emit(v, OP_LOAD, 1);
  emit(v, OP_PRINT, 0);
  emit(v, OP_HALT, 0);
}

int main(void) {
  run_case("fact", build_fact, "3628800\n");
  run_case("fib", build_fib, "75025\n");
  run_case("gcd", build_gcd, "21\n");
  run_case("reverse", build_reverse, "9\n8\n7\n6\n5\n4\n3\n2\n1\n0\n");
  run_case("collatz", build_collatz, "111\n");
  run_case("sumsq", build_sumsq, "338350\n");
  printf("vm: %d failures\n", failures);
  return failures == 0 ? 0 : 1;
}
