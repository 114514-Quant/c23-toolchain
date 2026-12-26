// FEATURES: lang.diag.werror
// MODE: compile-fail
// CFLAGS: -Wall -Werror
// DIAG: error: .* \[-Werror=unused-variable\]
// -Werror promotes the -Wall unused-variable warning to an error.
int f(void) { int unused_v; return 0; }
int main(void) { return f(); }
