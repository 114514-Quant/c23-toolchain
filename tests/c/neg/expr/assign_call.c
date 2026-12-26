// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// assignment to a function call result (rvalue)
int f(void);
int main(void) { f() = 1; return 0; }
