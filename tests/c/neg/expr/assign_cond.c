// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// assignment to a conditional expression result (rvalue in C)
int main(void) { int a = 1, b = 2, c = 0; (c != 0 ? a : b) = 3; return 0; }
