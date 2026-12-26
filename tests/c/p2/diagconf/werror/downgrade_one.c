// FEATURES: lang.diag.werror lang.diag.wno
// MODE: compile-fail
// CFLAGS: -Wall -Werror -Wno-error=unused-variable
// DIAG: error: .*unused-function
// DIAG: warning: .*unused-variable
// -Wno-error=unused-variable demotes that one warning back to a warning
// while every other warning (here unused function) is still an error.
static void unused_fn(void) { }
int f(void) { int unused_v; return 0; }
int main(void) { return f(); }
