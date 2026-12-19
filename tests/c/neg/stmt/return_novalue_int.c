// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: clang
// return without a value in a function returning int
int f(void) { return; }
int main(void) { return f(); }
