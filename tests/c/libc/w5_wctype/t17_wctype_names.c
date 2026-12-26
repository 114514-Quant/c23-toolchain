// FEATURES: libc.wctype.wctype
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

int main(void) {
  const char *names[12] = {
    "alnum", "alpha", "blank", "cntrl", "digit", "graph",
    "lower", "print", "punct", "space", "upper", "xdigit"
  };
  wctype_t d[12];
  for (int i = 0; i < 12; i++) {
    d[i] = wctype(names[i]);
    if (d[i] == 0) return 1;
  }
  if (wctype("alnum") != d[0]) return 2;
  if (wctype("xdigit") != d[11]) return 3;
  return 0;
}
