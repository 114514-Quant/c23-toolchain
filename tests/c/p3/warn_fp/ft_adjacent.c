// FEATURES: lang.diag.fallthrough
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wimplicit-fallthrough
// An annotation in a second adjacent block comment (`*//* FALLTHROUGH */`) is
// recognized wherever it sits relative to the next case label (gcc rule).
int f(int x) {
  int r = 0;
  switch (x) {
  case 1:
    r = 1; /* FALLTHROUGH *//* FALLTHROUGH */
  case 2:
    r = 2; /* calls never return *//* FALLTHROUGH */
  default:
    r = 3;
  }
  return r;
}
