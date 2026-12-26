// FEATURES: lang.diag.fallthrough
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: unannotated fall-through between switch labels \[-Wimplicit-fallthrough\]
// A comment that merely CONTAINS the phrase is not a gcc level-3 annotation
// (the comment text must BE the annotation) — negative case.
int f(int x) {
  int r = 0;
  switch (x) {
  case 1:
    r = 1;
    /* falls through here */
  case 2:
    r = 2;
    break;
  }
  return r;
}
