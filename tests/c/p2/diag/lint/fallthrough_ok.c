// FEATURES: lang.diag.fallthrough lang.diag.wextra
// MODE: compile
// CFLAGS: -Wextra
// NODIAG: fall-through
int f(int x) {
  int r = 0;
  switch (x) {
  case 1: r = 2; [[fallthrough]];
  case 2: r = 3; break;
  }
  return r;
}
int main(void) { return f(1); }
