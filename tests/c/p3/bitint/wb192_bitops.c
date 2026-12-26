// FEATURES: lang.type.bitint lang.expr.bitwise
// MODE: run
// ORACLE: none
// Wide _BitInt(192) bitwise operations (AND/OR/XOR/NOT), checked limb-wise.
#include <stdio.h>


static void pl(const char *tag, unsigned _BitInt(192) v) {
  unsigned long long *l = (unsigned long long *)&v;
  printf("%s %016llx %016llx %016llx\n", tag, l[0], l[1], l[2]);
}

int main(void) {
  // env: A = 0x0123456789abcdef0123456789abcdef0123456789abcdef
  // env: B = -0x00000000000000000000000000000000000000000000ff01
  unsigned _BitInt(192) a = 0x0123456789abcdef0123456789abcdef0123456789abcdefuwb;
  unsigned _BitInt(192) b = -0xff01;
  // gen: "and" + hexlimbs(A & B, 3)
  // gen: "or" + hexlimbs(A | B, 3)
  // gen: "xor" + hexlimbs(A ^ B, 3)
  // gen: "nota" + hexlimbs((1 << 192) - 1 - A, 3)
  // gen: "notb" + hexlimbs((1 << 192) - 1 - B, 3)
  // gen: "mix" + hexlimbs((A & B) | (A ^ B), 3)
  pl("and", a & b);
  pl("or", a | b);
  pl("xor", a ^ b);
  pl("nota", ~a);
  pl("notb", ~b);
  pl("mix", (a & b) | (a ^ b));
  return 0;
}
