// FEATURES: lang.expr.const-expr
// ORACLE: any
// MODE: compile-fail
// DIAG: error: initializer element is not a compile-time constant
// Annex F.8.2 must not over-accept: a non-constant operand still rejects.
static double g = 1.0;
static double y = g + 1.0;
int main(void) { return 0; }
