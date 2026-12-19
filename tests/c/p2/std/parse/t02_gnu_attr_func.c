// FEATURES: lang.gnu.attribute lang.gnu.attr-noreturn
// ORACLE: any
__attribute__((noreturn)) void die(void);
__attribute__((unused)) static int helper(int a) { return a + 1; }
int main(void) {
  return helper(4) == 5 ? 0 : 1;
}
