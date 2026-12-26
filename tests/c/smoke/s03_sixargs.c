// FEATURES: lang.prog.smoke lang.func.definition lang.expr.arith
// EXIT: 92
// ORACLE: any
int f(int a, int b, int c, int d, int e, int g) { return a - b + c * d - e / g; }
int main(void) { return f(100, 1, 2, 3, 50, 5) - f(0, 0, 0, 0, 0, 1) + -3; }
