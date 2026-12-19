// FEATURES: lang.diag.call-args
// MODE: compile-fail
// too few arguments through a function pointer
int (*fp)(int);
int main(void) { return fp(); }
