// FEATURES: lang.diag.break-outside
// MODE: compile-fail
// ORACLE: any
int main(void) {
  continue; /* continue outside a loop */
  return 0;
}
