// FEATURES: lang.gnu.attr-misc lang.diag.warning
// MODE: compile
// DIAG: nonnull
__attribute__((nonnull)) void f(void *p);

int main(void) {
  f(0);
  return 0;
}
