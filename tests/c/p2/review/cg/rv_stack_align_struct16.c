// p2/review/cg/rv_stack_align_struct16: a stack-passed argument whose
// alignment is 16 must be placed at a 16-byte-aligned offset in the
// outgoing argument area (psABI 3.2.3 step 7: stack arguments are aligned
// to their natural alignment). With three 8-byte stack integers before it,
// struct A16{long a,b} __attribute__((aligned(16))) belongs at offset 32;
// c23cc packs it at offset 24, so the callee (which follows the real ABI)
// reads the wrong eightbyte.
// FEATURES: lang.func.struct-arg lang.func.many-args lang.gnu.attr-aligned
// FILES: aux/rv_stack_align_struct16.s
#include <stdio.h>
struct A16 { long a, b; } __attribute__((aligned(16)));
extern long f9a(int, int, int, int, int, int, int, int, int, struct A16);
int main(void) {
  struct A16 s = { 42, 7 };
  printf("%ld\n", f9a(1, 2, 3, 4, 5, 6, 7, 8, 9, s));
  return 0;
}
