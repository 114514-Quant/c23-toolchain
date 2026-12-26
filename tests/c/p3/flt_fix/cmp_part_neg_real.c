// FEATURES: lang.expr.member lang.diag.type-mismatch
/* __real__ requires an arithmetic operand. */
// MODE: compile-fail
// ORACLE: none
// DIAG: wrong type argument to __real
char *p;
int main(void) {
    return (int)__real__ p;
}
