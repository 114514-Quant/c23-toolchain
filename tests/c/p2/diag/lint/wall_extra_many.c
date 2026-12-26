// FEATURES: lang.diag.warning lang.diag.wall lang.diag.wextra
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: unused variable 'a'
// DIAG: set but not used
// DIAG: unused parameter 'p'
int f(int p) { int a = 1; int b = 0; b = 2; return 0; }
int main(void) { return f(3); }
