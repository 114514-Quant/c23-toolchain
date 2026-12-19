// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: clang
// return of a pointer from a function returning int
int f(void) { int x; return &x; }
int main(void) { return f(); }
