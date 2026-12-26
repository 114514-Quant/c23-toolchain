// p2/review/cg/rv_alignof_attr16: _Alignof must honor __attribute__((aligned(16)))
// on a struct type (C23 6.5.3.4 + GCC documented behavior for the attribute).
// GCC and clang report 16; c23cc reports 8, which is the root cause of the
// misplacement of 16-aligned struct stack arguments (see
// rv_stack_align_struct16): the ABI layer lays out outgoing stack arguments
// using the (wrong) type alignment.
// FEATURES: lang.gnu.attr-aligned lang.decl.alignof
#include <stdio.h>
struct A16 { long a, b; } __attribute__((aligned(16)));
int main(void) {
  printf("%d\n", (int)_Alignof(struct A16));
  return 0;
}
