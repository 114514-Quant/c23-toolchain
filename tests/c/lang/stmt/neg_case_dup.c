// FEATURES: lang.diag.case-dup
// MODE: compile-fail
// ORACLE: any
int f(int x) {
  switch (x) {
  case 1:
    return 1;
  case 1: /* duplicate case value */
    return 2;
  }
  return 0;
}
int main(void) { return f(0); }
