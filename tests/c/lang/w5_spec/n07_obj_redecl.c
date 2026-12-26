// FEATURES: lang.diag.redecl
// MODE: compile-fail
// ORACLE: clang
// C23 6.7p3: an identifier shall not be declared twice in the same scope with conflicting types
int x = 1;
double x = 2; /* conflicting redeclaration */
int main(void) { return 0; }
