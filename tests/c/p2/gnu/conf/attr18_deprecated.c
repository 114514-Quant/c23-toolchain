// FEATURES: lang.gnu.attr-misc lang.diag.warning
// MODE: compile
// DIAG: deprecated
__attribute__((deprecated)) int old(void);
__attribute__((deprecated("use new2"))) int old2(void);

int main(void) {
  return old() + old2();
}
