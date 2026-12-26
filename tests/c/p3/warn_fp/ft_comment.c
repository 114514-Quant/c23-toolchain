// FEATURES: lang.diag.fallthrough
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wimplicit-fallthrough
// A GCC level-3 fall-through annotation comment before the case label
// suppresses -Wimplicit-fallthrough.
int f(int x) {
  int r = 0;
  switch (x) {
  case 1:
    r = 1;
    /* FALLTHROUGH */
  case 2:
    r = 2;
    break;
  }
  return r;
}
int main(void) { return f(1); }
