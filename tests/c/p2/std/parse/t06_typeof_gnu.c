// FEATURES: lang.gnu.typeof
// ORACLE: any
int main(void) {
  int a = 5;
  __typeof__(int) b = a * 2;
  __typeof__(a) c = b + 1;
  return (b == 10 && c == 11) ? 0 : 1;
}
