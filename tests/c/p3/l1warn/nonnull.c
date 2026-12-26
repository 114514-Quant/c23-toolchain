// FEATURES: lang.gnu.attr-misc lang.diag.warning
// MODE: compile
// DIAG: warning: argument 1 null where non-null expected .*-Wnonnull
// Passing a null pointer constant to a __attribute__((nonnull)) parameter warns.
void f(char *p);
__attribute__((nonnull)) void g(char *p) { (void)p; }
int main(void) {
  g(0);
  return 0;
}
