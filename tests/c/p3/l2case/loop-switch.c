// FEATURES: lang.stmt.switch lang.std.gnu-ext-pre23
// ORACLE: gcc
// MODE: run
// EXIT: 42
// A switch with case ranges inside a loop: break leaves the switch, the loop continues.
int main(void) {
  int sum = 0;
  for (int i = 0; i < 10; i = i + 1) {
    switch (i) {
    case 2 ... 4:
    case 7: sum = sum + 10; break;
    case 0 ... 1: sum = sum + 1; break;
    default: sum = sum + 100;
    }
  }
  return sum % 100;
}
