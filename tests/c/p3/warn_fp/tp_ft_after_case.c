// FEATURES: lang.diag.fallthrough
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: unannotated fall-through between switch labels \[-Wimplicit-fallthrough\]
// An annotation written AFTER the next case label annotates the later edge, not
// the 1->2 edge: the 1->2 fall-through must still be reported (negative).
int f(int x) {
  int r = 0;
  switch (x) {
  case 1:
    r = 1;
  case 2:
    /* FALLTHROUGH */ r = 2;
    break;
  }
  return r;
}
