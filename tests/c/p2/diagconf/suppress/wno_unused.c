// FEATURES: lang.diag.wno
// MODE: compile
// CFLAGS: -Wall -Wno-unused-variable
// DIAG: unused-but-set
// NODIAG: unused variable
// -Wno-unused-variable turns off just that warning; other -Wall
// warnings (here set-but-unused) stay on.
int f(void) { int unused_v; int set_but_unused; set_but_unused = 5; return 0; }
