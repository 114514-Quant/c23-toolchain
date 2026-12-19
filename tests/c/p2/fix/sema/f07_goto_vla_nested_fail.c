// FEATURES: lang.stmt.goto lang.decl.vla
// MODE: compile-fail
// C11 6.8.6.1p1: a goto shall not jump into the scope of a variably modified
// type, here a VLA declared in a nested block the label lives in; GCC/clang
// reject this ("cannot jump ... variably modified type").
int main(void) {
  int n = 2;
  goto in;
  { int a[n]; in: a[0] = 1; }
  return 0;
}
