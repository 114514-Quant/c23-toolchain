// FEATURES: lang.diag.lvalue
// MODE: compile-fail
/* violates 6.5.16p2: the left operand of = must be a modifiable lvalue;
   a const object is not */
int main(void) {
  int x = 1;
  const int c = 1;
  c = 2;
  return 0;
}
