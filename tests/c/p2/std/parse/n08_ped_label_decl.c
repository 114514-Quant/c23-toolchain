// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// FEATURES: lang.std.pedantic-c23
// DIAG: ISO C does not allow a label to precede a declaration
int main(void) {
  goto lab;
lab:
  int x = 1;
  return x - 1;
}
