// FEATURES: lang.diag.goto-label
// MODE: compile-fail
// ORACLE: any
int main(void) {
  goto nowhere; /* undefined label */
  return 0;
}
