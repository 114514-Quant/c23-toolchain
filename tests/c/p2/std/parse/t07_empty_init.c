// FEATURES: lang.init.empty-braces
// ORACLE: any
struct S { int a; int b; };
int main(void) {
  int x = {};
  struct S s = {};
  int arr[3] = {};
  return (x == 0 && s.a == 0 && s.b == 0 && arr[2] == 0) ? 0 : 1;
}
