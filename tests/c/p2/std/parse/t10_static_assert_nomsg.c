// FEATURES: lang.decl.static-assert-nomsg
// ORACLE: any
_Static_assert(1);
_Static_assert(2 + 2 == 4);
int main(void) {
  _Static_assert(sizeof(int) >= 2);
  return 0;
}
