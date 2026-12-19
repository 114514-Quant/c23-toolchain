// FEATURES: lang.diag.wno lang.diag.werror
// MODE: compile
// CFLAGS: -Wall -Werror -w
// NODIAG: warning:
// NODIAG: error:
// -w wins over -Werror: all warnings (here an unused variable) are
// suppressed, the compile succeeds.
int main(void) { int unused_v; return 0; }
