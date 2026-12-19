// FEATURES: lang.diag.lvalue
// MODE: compile-fail
/* violates 6.5.16p2: the left operand of = must be a modifiable lvalue,
   not an arithmetic expression */
int main(void) {
  int x = 5;
  x + 1 = 2;
  return 0;
}
