// FEATURES: lang.gnu.attr-misc lang.diag.unused
// MODE: compile
// DIAG: unused.result
__attribute__((warn_unused_result)) int f(void);

int main(void) {
  f();
  return 0;
}
