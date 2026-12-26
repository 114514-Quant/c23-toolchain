// MODE: run
// CFLAGS: -std=c11
// FEATURES: lang.std.c11-mode lang.std.nonproto-decl
// ORACLE: any
int f() {
  return 42;
}
int main(void) {
  return f() == 42 ? 0 : 1;
}
