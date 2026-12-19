// FEATURES: lang.gnu.attr-format lang.diag.format
// MODE: compile
// DIAG: format
__attribute__((format(printf, 1, 2))) int myf(const char *fmt, ...);

int main(void) {
  return myf("%d", 1.5);
}
