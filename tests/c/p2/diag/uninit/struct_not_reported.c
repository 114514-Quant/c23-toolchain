// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// NODIAG: uninitialized
// Aggregates are never reported (conservative: a partial assignment
// initializes part of the object, and tracking members is out of scope
// for the simple flow analysis).
struct S { int a; int b; };
int f(int c) {
  struct S s;
  s.a = c;
  return s.a + s.b;
}
int main(void) { return f(1); }
