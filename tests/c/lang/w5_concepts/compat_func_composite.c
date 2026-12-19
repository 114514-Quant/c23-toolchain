// FEATURES: lang.type.compat
// MODE: run
// 6.2.7p4 - the composite type of int f() and int f(void) has a prototype
int f();
int f(void) { return 42; }
int main(void) { return f() == 42 ? 0 : 1; }
