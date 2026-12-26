/* clang-compiled callee for xi_w127_neg: returns _BitInt(127) -1 (clang's
 * canonical form zero-fills the padding above bit 126) and checks a
 * _BitInt(127) argument against -1 by comparing whole limbs. */
typedef _BitInt(127) I;

I neg(void) { return -1; }

int takes(I x) { return x == -1; }
