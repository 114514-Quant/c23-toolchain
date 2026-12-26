// FEATURES: lang.gnu.attribute
// ORACLE: any
int x __asm__("myx") = 5;
int main(void) {
  return x == 5 ? 0 : 1;
}
