// FEATURES: lang.diag.return-type
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: control reaches end of non-void function \[-Wreturn-type\]
// A reachable end without a return must still be reported (negative case).
int f(int x) { if (x) return 1; }
int main(void) { return f(0); }
