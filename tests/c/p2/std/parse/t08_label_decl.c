// FEATURES: lang.stmt.labels-c23
// ORACLE: any
int main(void) {
  int r = 0;
  goto lab;
  r = 1;
lab:
  int done = 1;
  return done && r == 0 ? 0 : 1;
}
