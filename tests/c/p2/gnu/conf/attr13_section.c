// FEATURES: lang.gnu.attr-section lang.gnu.attribute
// MODE: run
__attribute__((section("mydata"))) int sv = 1;
__attribute__((section("mytext"))) int sf(void) { return sv + 1; }

int main(void) {
  return sf() - 2;
}
