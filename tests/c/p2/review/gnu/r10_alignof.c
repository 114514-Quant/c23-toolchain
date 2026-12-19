// r10: __alignof__ / __alignof__ conformance: the fundamental alignment of the expression's
// type, the declared alignment of a named object (raised by _Alignas), and alignments of
// x86-64 types (long double is 16-byte aligned).
// FEATURES: lang.gnu.alignof-expr lang.decl.alignas
#include <stdio.h>
struct S { char c; double d; };
struct P { char a; char b; };
int main(void) {
  _Alignas(16) char b;
  _Alignas(32) int i;
  char c;
  int arr[4];
  struct S s;
  long long ll;
  void *vp;
  printf("%d %d %d\n", (int)__alignof__(char), (int)__alignof__(double),
         (int)__alignof__(long double));          /* 1 8 16 */
  printf("%d %d\n", (int)__alignof__(struct S), (int)__alignof__(struct P));  /* 8 1 */
  printf("%d %d\n", (int)__alignof__(b), (int)__alignof__(i));  /* 16 32 */
  printf("%d %d\n", (int)__alignof__(arr[0]), (int)__alignof__(s.d));  /* 4 8 */
  printf("%d %d\n", (int)__alignof__(ll), (int)__alignof__(vp));  /* 8 8 */
  printf("%d %d\n", (int)_Alignof(char), (int)_Alignof(int));   /* 1 4 */
  return 0;
}
