// FEATURES: lang.gnu.attribute lang.diag.goto-label
// ORACLE: any
int main(void) {
  int i = 0;
top: __attribute__((unused))
  i = i + 1;
  if (i < 2) goto top;
  return i == 2 ? 0 : 1;
}
