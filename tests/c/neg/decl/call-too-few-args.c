// FEATURES: lang.diag.call-args
// MODE: compile-fail
// 6.5.3.3 - the number of arguments shall agree with the prototype
void f(int, int);
void g(void) { f(1); }
