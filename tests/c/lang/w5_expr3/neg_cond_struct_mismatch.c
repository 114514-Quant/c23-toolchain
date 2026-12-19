// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
/* violates 6.5.15p6: struct/union operands of ?: must have compatible types */
struct A { int x; };
struct B { int y; };
int main(void) {
  int c = 0;
  struct A a = {1};
  struct B b = {2};
  struct A r = c ? a : b;
  return r.x;
}
