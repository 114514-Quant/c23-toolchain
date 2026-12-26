// FEATURES: lang.diag.fallthrough lang.gnu.attribute
// ORACLE: any
int f(int v) {
  int r = 0;
  switch (v) {
    case 0:
      r = 1;
      __attribute__((fallthrough));
    case 1:
      r = r + 10;
      break;
  }
  return r;
}
int main(void) {
  return f(0) == 11 ? 0 : 1;
}
