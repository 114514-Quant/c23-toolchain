// FEATURES: lang.diag.fallthrough
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wimplicit-fallthrough
// A `//` line-comment annotation on its own line before the case label must
// suppress the warning (gcc accepts this).
int f(int x) {
  int r = 0;
  switch (x) {
  case 1:
    r = 1;
    // fallthrough
  case 2:
    r = 2;
    break;
  }
  return r;
}
