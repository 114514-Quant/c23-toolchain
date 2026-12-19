// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
/* violates 6.5.16.1p2: a char* right operand is not convertible to int */
int main(void) {
  int x;
  x = "str";
  return x;
}
