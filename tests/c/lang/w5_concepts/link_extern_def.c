// FEATURES: lang.decl.storage-extern
// MODE: run
// 6.2.2p4 - an extern declaration and a later definition name the same object
int n = 5;
int m;
int main(void) {
  {
    extern int m;
    m = 7;
  }
  return (n == 5 && m == 7) ? 0 : 1;
}
