// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// void value used in arithmetic
void f(void);
int main(void) { return f() + 1; }
