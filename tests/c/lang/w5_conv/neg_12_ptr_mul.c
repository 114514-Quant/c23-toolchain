// FEATURES: lang.expr.arith lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// neg: p * 2 violates 6.5.5p2 (operands of * shall have arithmetic type)
int main(void) { int *p = 0; return (int)(p * 2); }
