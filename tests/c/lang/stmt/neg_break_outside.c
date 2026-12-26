// FEATURES: lang.diag.break-outside
// MODE: compile-fail
// ORACLE: any
int main(void) {
  break; /* break outside a loop or switch */
  return 0;
}
