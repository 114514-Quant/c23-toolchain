// FEATURES: lang.diag.return-type
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wreturn-type
// A call to a noreturn function (exit, or a _Noreturn declaration) makes the
// end of the function unreachable, so no -Wreturn-type may fire.
#include <stdlib.h>
_Noreturn void die(void);
int f(int c) { if (c) return 1; exit(1); }
int g(int c) { if (c) return 2; return 0; }
int main(void) { return 0; }
