// FEATURES: lang.func.main-implicit-return
// MODE: run
// EXIT: 3
// CFLAGS: -fPIC
int g = 1;
int main(void) {
  g += 2;
  return g;
}
