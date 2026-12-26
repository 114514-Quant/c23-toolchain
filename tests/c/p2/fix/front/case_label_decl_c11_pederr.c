// FEATURES: lang.stmt.labels-c23 lang.std.pedantic-c23
// With -pedantic-errors the same pre-C23 label-before-declaration is an
// error (GCC 13: pedwarn upgraded by -pedantic-errors).
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// DIAG: error: .*label
int main(void) {
  switch (1) {
    case 1: int x = 1; return x - 1;
    default: break;
  }
  return 0;
}
