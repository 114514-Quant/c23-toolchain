// FEATURES: lang.diag.fallthrough
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: unannotated fall-through between switch labels \[-Wimplicit-fallthrough\]
// An annotation BEFORE a statement that then falls through does not annotate
// that edge: the comment must be the last thing before the label (negative).
int f(int x) {
  int r = 0;
  switch (x) {
  case 1:
    /* FALLTHROUGH */ r = 1;
  case 2:
    r = 2;
    break;
  }
  return r;
}
