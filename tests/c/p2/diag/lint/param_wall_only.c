// FEATURES: lang.diag.wextra lang.diag.options
// MODE: compile
// CFLAGS: -Wall
// NODIAG: unused parameter
int f(int p) { return 1; }
int main(void) { return f(2); }
