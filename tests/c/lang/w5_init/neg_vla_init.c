// FEATURES: lang.decl.vla lang.init.array
// MODE: compile-fail
// ORACLE: any
// C23 6.7.10p2: the entity to be initialized shall not be a variable length
// array.
int main(void) {
  int n = 2;
  int v[n] = {1}; /* VLAs cannot be initialized */
  return v[0];
}
