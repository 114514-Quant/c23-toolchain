// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
/* violates 6.5.10p2: floating operands are not integer types */
int main(void) {
  double d = 1.5;
  return d & 2;
}
