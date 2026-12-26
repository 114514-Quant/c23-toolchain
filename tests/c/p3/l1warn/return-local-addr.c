// FEATURES: lang.diag.warning
// MODE: compile
// DIAG: warning: function returns address of local variable .*-Wreturn-local-addr
// -Wreturn-local-addr is on by default: returning the address of an automatic local warns.
int *f(void) {
  int x = 1;
  return &x;
}
