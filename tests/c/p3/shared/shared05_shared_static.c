// FEATURES: lang.diag.options
// MODE: compile-fail
// CFLAGS: -shared -static
// DIAG: cannot mix '-shared' with '-static'
// ORACLE: none
// A shared object cannot be statically linked; the driver rejects the mix.
int f(void) { return 0; }
