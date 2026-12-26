// FEATURES: lang.diag.case-dup
// MODE: compile-fail
/* C23 6.8.5.3p3: no two case constants shall have the same value after
   conversion; 65 and 'A' both convert to 65. */
int f(int x) {
  switch (x) {
  case 65:
    return 1;
  case 'A': /* same value as 65 after conversion */
    return 2;
  }
  return 0;
}
int main(void) { return f(0); }
