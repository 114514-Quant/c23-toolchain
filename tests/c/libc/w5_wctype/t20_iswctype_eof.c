// FEATURES: libc.wctype.iswctype
// MODE: run
// EXIT: 0
// ORACLE: any
/* WEOF is in no class, through the descriptor path too. */
#include <wctype.h>

int main(void) {
  const char *props[12] = {
    "alnum", "alpha", "blank", "cntrl", "digit", "graph",
    "lower", "print", "punct", "space", "upper", "xdigit"
  };
  for (int i = 0; i < 12; i++)
    if (iswctype(WEOF, wctype(props[i])) != 0) return 1;
  return 0;
}
