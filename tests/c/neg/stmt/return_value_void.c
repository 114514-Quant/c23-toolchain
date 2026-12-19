// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: clang
// return with a value in a void function
void f(void) { return 1; }
int main(void) { f(); return 0; }
