// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
/* violates 6.5.16.1p2: left and right operands of = must have compatible types */
struct A { int x; };
struct B { int y; };
int main(void) {
  struct A a;
  struct B b;
  a = b;
  return 0;
}
