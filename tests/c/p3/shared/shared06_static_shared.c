// FEATURES: lang.diag.options
// MODE: compile-fail
// CFLAGS: -static -shared
// DIAG: cannot mix '-shared' with '-static'
// ORACLE: none
// The mix is rejected in either order.
int f(void) { return 0; }
