// FEATURES: lang.diag.lvalue
// MODE: compile-fail
/* violates 6.5.16p2: a const-qualified element is not a modifiable lvalue */
int main(void) {
  const int a[2] = {1, 2};
  a[0] = 3;
  return 0;
}
