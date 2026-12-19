// FEATURES: lang.prog.smoke lang.func.definition lang.expr.arith
// EXIT: 42
// ORACLE: any
int add(int a, int b) { return a + b; }
int main(void) {
  int x = 40;
  int y = add(x, 2);
  return y;
}
