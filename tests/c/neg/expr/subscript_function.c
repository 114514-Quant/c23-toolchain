// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// subscript on a function
int f(void);
int main(void) { return f[0]; }
