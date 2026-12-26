// FEATURES: lang.diag.options
// MODE: compile-fail
// CFLAGS: -shared -pie
// DIAG: cannot mix '-shared' with '-pie'
// ORACLE: none
// -shared semantics are unchanged by the PIE option work.
int f(void) { return 7; }
