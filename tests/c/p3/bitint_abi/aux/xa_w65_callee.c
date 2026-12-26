/* clang-compiled callee: wide _BitInt(65) parameters and return values.
 * Built to aux/xa_w65_callee.s with clang -std=c2x -S; the .s is checked in so
 * the suite links real clang-15 codegen against c23cc objects. */
_BitInt(65) add65(_BitInt(65) a, _BitInt(65) b) { return a + b; }
_BitInt(65) mul65(_BitInt(65) a, _BitInt(65) b) { return a * b; }
_BitInt(65) neg65(_BitInt(65) a) { return -a; }
_BitInt(65) mix65(_BitInt(65) a, int n) { return a - (_BitInt(65))n; }
