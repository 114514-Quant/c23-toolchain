// FEATURES: lang.diag.call-args
// MODE: compile-fail
// argument passed to a function taking no parameters
void f(void);
int main(void) { f(1); return 0; }
