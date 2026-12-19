// FEATURES: lang.diag.call-args
// MODE: compile-fail
// too many arguments for a non-variadic prototype
void f(int a);
int main(void) { f(1, 2); return 0; }
