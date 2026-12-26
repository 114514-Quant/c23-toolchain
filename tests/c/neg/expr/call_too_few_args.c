// FEATURES: lang.diag.call-args
// MODE: compile-fail
// too few arguments for a non-variadic prototype
void f(int a);
int main(void) { f(); return 0; }
