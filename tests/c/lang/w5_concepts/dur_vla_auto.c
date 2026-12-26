// FEATURES: lang.decl.vla
// MODE: run
// 6.2.4p6 - a VLA has automatic storage duration; sizeof is evaluated at
// runtime
int sized(int n) {
  int a[n];
  return (int)sizeof(a);
}
int main(void) {
  return sized(10) == 40 ? 0 : 1;
}
