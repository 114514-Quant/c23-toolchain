// FEATURES: libc.wctype.wctype
// MODE: run
// EXIT: 0
// ORACLE: any
/* The twelve class descriptors are pairwise distinct. */
#include <wctype.h>

int main(void) {
  wctype_t d[12];
  const char *names[12] = {
    "alnum", "alpha", "blank", "cntrl", "digit", "graph",
    "lower", "print", "punct", "space", "upper", "xdigit"
  };
  for (int i = 0; i < 12; i++) {
    d[i] = wctype(names[i]);
    if (d[i] == 0) return 1;
  }
  for (int i = 0; i < 12; i++)
    for (int j = i + 1; j < 12; j++)
      if (d[i] == d[j]) return 2;
  return 0;
}
