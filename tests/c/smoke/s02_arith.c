// FEATURES: lang.prog.smoke lang.func.definition lang.expr.arith
// EXIT: 103
// ORACLE: any
int sq(int v) { return v * v; }
int main(void) { int a = 7; int b = sq(a) - 9; int c = b / 4 % 7; return c + (a < b) * 100; }
