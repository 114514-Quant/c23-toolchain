// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// 6.5.3.3 - the callee shall be a function or function pointer
int main(void) { int x = 1; return x(); }
