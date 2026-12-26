// FEATURES: lang.diag.werror lang.diag.unused
// MODE: compile-fail
// CFLAGS: -Werror=unused-function
// DIAG: error: 'h' defined but not used \[-Werror=unused-function\]
static int h(void) { return 1; }
int main(void) { return 0; }
