// FEATURES: lang.diag.multi-error
// MODE: compile-fail
// DIAG: error: .*undeclared_a
// NODIAG: undeclared identifier 'a'
// A failed initializer still declares the name; no cascade error on `a`.
int main(void) { int a = undeclared_a; return a; }
