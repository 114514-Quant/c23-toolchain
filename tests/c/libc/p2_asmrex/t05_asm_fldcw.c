/* t05: fnstcw/fldcw through %r12-%r15 base registers switch the x87 rounding
   mode; the control word is read, changed and restored through those
   registers, and the division runs with the pointers in %r15/%r14/%r13. */
#include <stdio.h>
// FEATURES: lang.gnu.asm-basic lang.type.long-double libc.stdio.printf

__asm__(
".text\n"
".globl asmrex_getcw\n"
"asmrex_getcw:\n"           /* unsigned short asmrex_getcw(void) */
"  subq $16, %rsp\n"
"  fnstcw 14(%rsp)\n"
"  movzwl 14(%rsp), %eax\n"
"  addq $16, %rsp\n"
"  ret\n"
".globl asmrex_setcw\n"
"asmrex_setcw:\n"           /* void asmrex_setcw(unsigned short cw) */
"  subq $16, %rsp\n"
"  movw %di, 12(%rsp)\n"
"  fldcw 12(%rsp)\n"
"  addq $16, %rsp\n"
"  ret\n"
".globl asmrex_rz_div\n"
"asmrex_rz_div:\n"          /* void asmrex_rz_div(const long double *a, const long double *b, long double *out) */
"  push %r15\n"
"  push %r14\n"
"  push %r13\n"
"  push %r12\n"
"  subq $16, %rsp\n"
"  fnstcw 14(%rsp)\n"
"  movzwl 14(%rsp), %eax\n"
"  andw $0xF3FF, %ax\n"     /* clear the RC bits */
"  orw $0x0C00, %ax\n"      /* RC = 11b: round toward zero */
"  movw %ax, 12(%rsp)\n"
"  fldcw 12(%rsp)\n"
"  movq %rdi, %r15\n"
"  movq %rsi, %r14\n"
"  movq %rdx, %r13\n"
"  fldt 0(%r15)\n"
"  fldt 0(%r14)\n"
"  fdivrp\n"                /* st1 / st0 = a / b, rounded toward zero */
"  fstpt 0(%r13)\n"
"  fldcw 14(%rsp)\n"        /* restore the caller's rounding mode */
"  addq $16, %rsp\n"
"  pop %r12\n"
"  pop %r13\n"
"  pop %r14\n"
"  pop %r15\n"
"  ret\n"
);
unsigned short asmrex_getcw(void);
void asmrex_setcw(unsigned short cw);
void asmrex_rz_div(const long double *a, const long double *b, long double *out);

int main(void) {
  long double a = 2.0L, b = 3.0L, q;
  unsigned short saved = asmrex_getcw();
  asmrex_rz_div(&a, &b, &q);          /* truncate inside, restore afterwards */
  long double nearest = a / b;        /* with the restored round-to-nearest mode */
  printf("near=%.20Lf cw=%04x\n", nearest, asmrex_getcw() & 0x0C00);
  /* the same division under an explicitly truncated control word must match q */
  asmrex_setcw((unsigned short)((saved & (unsigned short)~0x0C00) | 0x0C00));
  long double trunc_mode = a / b;
  asmrex_setcw(saved);
  if (q <= 0.6L || !(q < nearest)) { printf("BAD\n"); return 1; }
  if (trunc_mode != q) { printf("BAD2\n"); return 1; }
  printf("ok\n");
  return 0;
}
