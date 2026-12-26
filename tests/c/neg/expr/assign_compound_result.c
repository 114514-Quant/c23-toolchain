// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// assignment to the result of a compound assignment (rvalue in C)
int main(void) { int x = 0; (x += 1) = 2; return 0; }
