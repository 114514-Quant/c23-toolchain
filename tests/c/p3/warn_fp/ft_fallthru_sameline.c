// FEATURES: lang.diag.fallthrough
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wimplicit-fallthrough
// `FALLTHRU` (gcc's accepted short form) directly before the label on the same
// line must suppress the warning.
int f(int x) {
  int r = 0;
  switch (x) {
  case 1:
    r = x; /* FALLTHRU */ case 2:
    r = 2;
    break;
  }
  return r;
}
