// FEATURES: lang.diag.undeclared
// MODE: compile-fail
// ORACLE: any
int main(void) {
  if (undefined_variable > 0)
    return 1;
  return 0;
}
