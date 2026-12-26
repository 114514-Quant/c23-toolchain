// FEATURES: lang.diag.fallthrough
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wimplicit-fallthrough
// An annotation on the SAME LINE as the case label, before the label, must
// suppress the warning (gcc accepts this).
int f(int x) {
  int r = 0;
  switch (x) {
  case 1:
    r = 1; /* FALLTHROUGH */ case 2:
    r = 2;
    break;
  }
  return r;
}
