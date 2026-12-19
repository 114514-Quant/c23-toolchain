// FEATURES: lang.decl.typeof lang.decl.typeof-unqual
// ORACLE: any
int main(void) {
  int a = 42;
  typeof(a) b = a + 1;
  typeof(1 + 1) c = 10;
  typeof_unqual(const int) d = 5;
  return (b == 43 && c == 10 && d == 5) ? 0 : 1;
}
