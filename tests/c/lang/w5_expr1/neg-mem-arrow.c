// FEATURES: lang.expr.member
// MODE: compile-fail
// ORACLE: any
struct S { int a; };
int main(void) {
  /* C23 6.5.2.3: the operand of '->' shall have type
     'pointer to structure or union' */
  int x = 1;
  return x->a;
}
