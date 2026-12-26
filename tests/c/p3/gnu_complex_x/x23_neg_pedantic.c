// xtest-cplx-23: imaginary constants are a GNU extension outside C23: with
// -std=c11 -pedantic-errors the compile must fail on the imaginary-constant
// pedwarn (gcc 13 rejects the same file under the same flags).
// FEATURES: lang.lex.float-suffix lang.decl.complex-declarator
// MODE: compile-fail
// ORACLE: none
// CFLAGS: -std=c11 -pedantic-errors
// DIAG: imaginary constants are a GNU extension
double g = 2.5i;
int main(void) { return 0; }
