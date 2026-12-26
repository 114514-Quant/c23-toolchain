// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// C23 6.5.4p2: the type name in a cast shall specify a scalar type; struct S
// is not scalar, so casting an int to it is a constraint violation.
struct S { int a; };
int main(void) {
  struct S s = (struct S)42;
  return s.a;
}
