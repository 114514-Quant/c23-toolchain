// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// C23 6.5.4p2: unless the type name specifies void, it shall specify a scalar
// type and the operand shall have scalar type. A struct is not a scalar.
struct S { int a; };
int main(void) {
  struct S s = {1};
  return (int)s;
}
