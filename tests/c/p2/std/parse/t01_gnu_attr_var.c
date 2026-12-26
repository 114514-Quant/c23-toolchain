// FEATURES: lang.gnu.attribute lang.gnu.attr-unused
// ORACLE: any
int main(void) {
  int x __attribute__((unused)) = 1;
  __attribute__((unused)) int y = 2;
  return x + y == 3 ? 0 : 1;
}
