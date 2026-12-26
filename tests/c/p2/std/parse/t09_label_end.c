// FEATURES: lang.stmt.labels-c23
// ORACLE: any
int main(void) {
  int i = 0;
again:
  i = i + 1;
  if (i < 3) goto again;
  return i == 3 ? 0 : 1;
}
