// FEATURES: lang.diag.werror
// MODE: compile-fail
// CFLAGS: -Werror=unused-variable
// DIAG: error: .*unused-variable
// -Werror=unused-variable promotes only that warning to an error.
int f(void) { int unused_v; return 0; }
int main(void) { return f(); }
