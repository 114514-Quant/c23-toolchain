// FEATURES: lang.diag.warning lang.diag.werror lang.diag.unused
// MODE: compile-fail
// CFLAGS: -Wall -Werror=unused-variable
// DIAG: error: unused variable 'v' \[-Werror=unused-variable\]
// -Werror still turns the (still-working) unused-variable warning into an error.
int main(void) { int v = 1; return 0; }
