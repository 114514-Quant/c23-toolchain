// FEATURES: lang.decl.storage-extern
// MODE: run
// 6.2.2p4 - a block-scope extern declaration inherits the internal linkage
// of the visible file-scope declaration
static int s = 5;
int main(void) {
  {
    extern int s;
    s = s + 1;
  }
  return s == 6 ? 0 : 1;
}
