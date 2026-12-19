// FEATURES: lang.expr.call lang.func.definition lang.expr.arith lang.stmt.return
// EXIT: 42
// ORACLE: any
static int add(int a, int b) { return a + b; }
static int chain(int x) { return add(add(x, 1), add(x, 2)); }
int main(void) { return chain(20) - 1; }
