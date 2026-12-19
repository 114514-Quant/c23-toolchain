// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.7.7.2 - an array size shall be greater than zero
int main(void) { int a[-1]; return 0; }
