// p2/review/cg/rv_stack_align_longdouble: a long double argument passed on
// the stack has 16-byte alignment and must sit at a 16-byte-aligned offset
// in the outgoing argument area. With three 8-byte stack integers before
// it, the long double belongs at offset 40 (from the callee's %rsp); c23cc
// packs it at offset 32, so the callee reads the wrong bytes.
// 1.0L = mantissa 0x8000000000000000, exponent word 0x3FFF.
// FEATURES: lang.type.long-double lang.func.many-args
// FILES: aux/rv_stack_align_longdouble.s
#include <stdio.h>
extern long f9l(int, int, int, int, int, int, int, int, int, long double);
int main(void) {
  printf("%ld\n", f9l(1, 2, 3, 4, 5, 6, 7, 8, 9, 1.0L));
  return 0;
}
