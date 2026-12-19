// FEATURES: lang.gnu.attr-misc lang.diag.warning
// MODE: compile
// DIAG: warning: ignoring return value of 'f', declared with attribute warn_unused_result .*-Wunused-result
// Discarding the result of a __attribute__((warn_unused_result)) function warns.
__attribute__((warn_unused_result)) int f(void) { return 1; }
int main(void) {
  f();
  return 0;
}
