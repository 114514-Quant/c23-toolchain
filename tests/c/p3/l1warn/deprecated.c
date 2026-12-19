// FEATURES: lang.gnu.attr-misc lang.diag.warning
// MODE: compile
// DIAG: warning: 'old' is deprecated .*-Wdeprecated-declarations
// Using a __attribute__((deprecated)) entity warns at the use site.
__attribute__((deprecated)) int old(void) { return 1; }
int main(void) {
  return old();
}
