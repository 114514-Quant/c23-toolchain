// FEATURES: libc.stdnoreturn.noreturn
// MODE: run
// C23 <stdnoreturn.h>
// C23 <stdnoreturn.h>: noreturn expands to _Noreturn.
#include <stdnoreturn.h>
#include <stdlib.h>

noreturn void bail(int code) { exit(code); }

int main(void) {
  bail(0); /* exits with status 0 */
  return 2; /* not reached */
}
