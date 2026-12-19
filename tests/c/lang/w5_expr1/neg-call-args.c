// FEATURES: lang.diag.call-args
// MODE: compile-fail
// ORACLE: any
int add(int a, int b) { return a + b; }
int main(void) {
  /* C23 6.5.2.2: the number of arguments shall agree with the
     prototype (two parameters, one argument) */
  return add(1);
}
