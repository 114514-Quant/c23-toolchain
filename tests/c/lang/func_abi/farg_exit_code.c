// FEATURES: lang.func.float-args lang.type.double-arith lang.expr.cast
// EXIT: 9
// ORACLE: any
static double d8(double a, double b, double c, double d,
                double e, double f, double g, double h) {
  return a + b * 2 + c * 3 + d * 4 + e * 5 + f * 6 + g * 7 + h * 8;
}
int main(void) {
  double r = d8(1, 2, 3, 4, 5, 6, 7, 8);
  return ((int)r % 10) + 5;
}
