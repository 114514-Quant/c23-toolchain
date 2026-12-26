// FEATURES: lang.diag.fallthrough
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wimplicit-fallthrough
// A GCC level-3 annotation at the END of a line, after the statement, with the
// case label on the NEXT line, must suppress the warning (gcc accepts this).
int f(int x) {
  int r = 0;
  switch (x) {
  case 1:
    r = 1; /* FALLTHROUGH */
  case 2:
    r = 2;
    break;
  }
  return r;
}
