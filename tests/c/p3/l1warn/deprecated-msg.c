// FEATURES: lang.gnu.attr-misc lang.diag.warning
// MODE: compile
// DIAG: warning: 'old' is deprecated: use new .*-Wdeprecated-declarations
// A deprecated attribute with a message appends the message to the warning.
__attribute__((deprecated("use new"))) int old(void) { return 1; }
int main(void) {
  return old();
}
