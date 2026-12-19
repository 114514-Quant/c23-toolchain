// FEATURES: lang.init.designated
// MODE: compile-fail
// ORACLE: any
// C23 6.7.10p5: a [constant-expression] designator shall not exceed the array
// bounds of a known-size array.
int main(void) {
  int a[2] = {[5] = 1}; /* index 5 out of bounds for int[2] */
  return a[0];
}
