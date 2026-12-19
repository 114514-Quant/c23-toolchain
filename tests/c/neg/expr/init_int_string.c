// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// ORACLE: clang
// string literal initializing an int object
int main(void) { int x = "abc"; return 0; }
