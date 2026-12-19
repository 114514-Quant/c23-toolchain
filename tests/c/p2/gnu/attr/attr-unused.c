// FEATURES: lang.gnu.attr-unused lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// NODIAG: unused
__attribute__((unused)) static int dead;
static int deadfn(void) __attribute__((unused));
static int deadfn(void) { return 0; }
int main(void) { return 0; }
