// FEATURES: lang.init.static-address
// MODE: compile-fail
// ORACLE: any
// C23 6.7.10p4: all expressions in an initializer for an object with static
// storage duration shall be constant expressions; a function call is not.
int f(void) { return 1; }
static int t = f();
int main(void) { return t; }
