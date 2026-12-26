// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.7.7.2 - an array size shall be an integer constant expression
int main(void) { int a[1.5]; return 0; }
