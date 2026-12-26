// FEATURES: lang.diag.fallthrough
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: unannotated fall-through between switch labels \[-Wimplicit-fallthrough\]
// Without an annotation the fall-through must still be reported (negative case).
int f(int x) {
  int r = 0;
  switch (x) {
  case 1:
    r = 1;
  case 2:
    r = 2;
    break;
  }
  return r;
}
int main(void) { return f(1); }
