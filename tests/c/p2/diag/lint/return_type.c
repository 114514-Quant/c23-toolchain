// FEATURES: lang.diag.warning lang.diag.return-type
// MODE: compile
// CFLAGS: -Wall
// DIAG: control reaches end of non-void function \[-Wreturn-type\]
int f(void) { }
int main(void) { return f(); }
