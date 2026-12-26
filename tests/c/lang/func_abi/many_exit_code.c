// FEATURES: lang.func.many-args lang.expr.call lang.expr.arith
// EXIT: 7
// ORACLE: any
static int sum9(int a, int b, int c, int d, int e, int f, int g, int h, int i) {
  return a + b + c + d + e + f + g + h + i;
}
int main(void) { return sum9(1, 2, 3, 4, 5, 6, 7, 8, 9) - 38; }
