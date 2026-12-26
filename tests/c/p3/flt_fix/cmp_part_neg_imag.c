// FEATURES: lang.expr.member lang.diag.type-mismatch
/* __imag__ requires a complex operand. */
// MODE: compile-fail
// ORACLE: none
// DIAG: wrong type argument to __imag
char *p;
int main(void) {
    return (int)__imag__ p;
}
