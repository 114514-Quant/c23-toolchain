// FEATURES: lang.func.func-pointer-call lang.decl.func-ptr
// EXIT: 42
// ORACLE: any
static int dbl(int x) { return 2 * x; }
int main(void) {
  int (*f)(int) = dbl;
  return f(21);
}
