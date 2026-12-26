// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// void value used as a scalar condition
void f(void);
int main(void) { int x = f() ? 1 : 2; return x; }
