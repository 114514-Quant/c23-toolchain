// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// C23 6.5.8: the relational operators require operands of real type or
// pointers to compatible object types; two structs are neither.
struct S { int a; };
int main(void) {
  struct S a = {1}, b = {2};
  return (a < b) ? 1 : 0;
}
