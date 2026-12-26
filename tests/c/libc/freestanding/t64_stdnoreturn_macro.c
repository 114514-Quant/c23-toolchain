// FEATURES: libc.stdnoreturn.noreturn lang.decl.noreturn
// MODE: run
#include <stdnoreturn.h>

/* The noreturn macro must be defined and expand to the _Noreturn specifier. */
#if !defined(noreturn)
#error "noreturn is not defined"
#endif

#define STR(x) #x
#define XSTR(x) STR(x)

static const char *expansion = XSTR(noreturn); /* "_Noreturn" */

static noreturn void spin(void) { for (;;) {} }
static _Noreturn void spin2(void) { for (;;) {} }

static int streq(const char *a, const char *b) {
  while (*a && *b) {
    if (*a != *b) return 0;
    a++; b++;
  }
  return *a == 0 && *b == 0;
}

int main(void) {
  if (!streq(expansion, "_Noreturn")) return 1;
  /* noreturn/_Noreturn functions can be declared, defined and addressed. */
  void (*const table[])(void) = {spin, spin2};
  if (table[0] != spin || table[1] != spin2) return 2;
  return 0;
}
