// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.7.1p3 - an object with static storage duration shall not be a VLA
void f(int n) {
  static int a[n];
}
