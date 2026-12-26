/* clang-compiled caller for xi_w127_neg_rev: drives the c23cc callees —
 * compares the returned _BitInt(127) -1 against (I)-1 by whole limbs and
 * passes -1 as an argument. */
typedef _BitInt(127) I;
extern I neg(void);
extern int takes(I x);
extern int a, b;

void w127_neg_rev_run(void) {
  a = neg() == (I)-1;
  b = takes((I)-1);
}
