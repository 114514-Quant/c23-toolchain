// FEATURES: lang.type.enum-fixed lang.decl.typedef lang.decl.struct
// MODE: run
// ORACLE: gcc
// The fixed underlying type may be named by a typedef; fixed-underlying
// enums work as struct members and in expressions.
#include <stdio.h>

typedef unsigned char UC;
typedef long long LL;

enum E : UC { A = 200 };
enum F : LL { B = -5 };
enum G : UC { C = 42 };

struct M {
  enum G g;
};

int main(void) {
  printf("%zu %zu\n", sizeof(enum E), sizeof(enum F));
  printf("%d %lld\n", A, (long long)B);
  printf("%d\n", A + C);            // both unsigned char, promote to int: 242
  struct M m = { C };
  printf("%d %zu\n", (int)m.g, sizeof(struct M));
  enum F b2 = B;
  printf("%lld\n", (long long)(b2 * 3));  // -15
  return 0;
}
