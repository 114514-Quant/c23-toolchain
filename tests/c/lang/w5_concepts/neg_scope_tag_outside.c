// FEATURES: lang.diag.undeclared
// MODE: compile-fail
// 6.2.1p8 - a struct tag declared in a block is not visible outside it
void f(void) {
  struct T { int a; };
}
int g(void) {
  struct T t;
  return t.a;
}
