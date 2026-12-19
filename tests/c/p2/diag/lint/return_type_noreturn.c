// FEATURES: lang.diag.return-type
// MODE: compile
// CFLAGS: -Wall
// NODIAG: control reaches end
_Noreturn void die(void) { for (;;) ; }
int f(void) { die(); }
int main(void) { return f(); }
