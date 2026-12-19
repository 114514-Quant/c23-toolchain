// FEATURES: lang.diag.undeclared
// MODE: compile-fail
// 6.5.1 - an identifier shall be declared before use
int main(void) { x = 1; return 0; }
