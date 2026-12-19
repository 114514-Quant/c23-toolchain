// FEATURES: lang.init.struct
// MODE: compile-fail
// ORACLE: gcc
// C23 6.7.10p3: more initializers than the struct has members.
struct S { int a; };
int main(void) {
  struct S s = {1, 2}; /* no second member */
  return s.a;
}
