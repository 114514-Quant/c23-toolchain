// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// C23 6.5.9p2: the equality operators require arithmetic operands, pointers
// to compatible types, or a pointer and a null pointer constant; two structs
// are none of these.
struct S { int a; };
int main(void) {
  struct S a = {1}, b = {2};
  return (a == b) ? 1 : 0;
}
