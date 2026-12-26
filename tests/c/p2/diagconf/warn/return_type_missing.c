// FEATURES: lang.diag.return-type
// MODE: compile
// CFLAGS: -Wall
// DIAG: warning: .*\[-Wreturn-type\]
// A non-void function that falls off the end without a return statement
// is diagnosed; the warning does not fail the compile.
int f(void) {
}
int main(void) { f(); return 0; }
