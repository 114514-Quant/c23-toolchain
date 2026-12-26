// FEATURES: lang.diag.options
// MODE: compile-fail
// CFLAGS: -shared -static-pie
// DIAG: cannot mix '-shared' with '-static-pie'
// ORACLE: none
int f(void) { return 8; }
