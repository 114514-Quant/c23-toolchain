// FEATURES: lang.diag.undeclared
// MODE: compile-fail
// 6.5.1 - implicit function declarations were removed in C23
int main(void) { f(); return 0; }
