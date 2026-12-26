// FEATURES: lang.diag.return-type
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wreturn-type
// The end of a non-void function is not reported when it is unreachable: an
// infinite loop without a reachable break never falls off the end.
int f(int x) { for (;;) { if (x) return 1; x = 0; } }
int g(int x) { while (1) { if (x) return 2; x = 1; } }
int main(void) { return f(0) + g(0); }
