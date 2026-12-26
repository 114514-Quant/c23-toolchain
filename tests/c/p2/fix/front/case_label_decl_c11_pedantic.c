// FEATURES: lang.stmt.labels-c23 lang.std.c11-mode
// Before C23 a declaration after a case label is a GNU/C23 extension:
// GCC 13 -std=c11 -pedantic pedwarns but still compiles.
// MODE: compile
// CFLAGS: -std=c11 -pedantic
// DIAG: warning: .* \[-Wpedantic\]
int main(void) {
  switch (1) {
    case 1: int x = 1; return x - 1;
    default: break;
  }
  return 0;
}
