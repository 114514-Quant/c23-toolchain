// FEATURES: lang.init.designated
// MODE: compile-fail
// ORACLE: any
// C23 6.7.10p5: a [constant-expression] designator requires an array-typed
// object; a scalar is not.
int main(void) {
  int x = {[0] = 1}; /* array designator on a scalar */
  return x;
}
