// FEATURES: lang.diag.call-args
// MODE: compile-fail
// too many arguments through a function pointer
int (*fp)(void);
int main(void) { return fp(1); }
