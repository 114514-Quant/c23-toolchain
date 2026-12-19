// FEATURES: lang.diag.warning lang.diag.werror lang.diag.wall lang.diag.wextra
// MODE: compile-fail
// CFLAGS: -Wall -Wextra -Werror
// DIAG: error: unused parameter 'p' \[-Werror=unused-parameter\]
int f(int p) { return 1; }
int main(void) { return f(2); }
