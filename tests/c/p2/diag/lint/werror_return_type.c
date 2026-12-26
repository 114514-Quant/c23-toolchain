// FEATURES: lang.diag.werror lang.diag.return-type
// MODE: compile-fail
// CFLAGS: -Werror=return-type
// DIAG: error: control reaches end of non-void function \[-Werror=return-type\]
int f(void) { }
int main(void) { return f(); }
