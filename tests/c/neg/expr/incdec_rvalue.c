// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// increment of an rvalue
int main(void) { int x = 1; x++++; return 0; }
