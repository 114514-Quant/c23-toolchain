// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>

struct __attribute__((packed)) S1 { int x; };
struct __attribute__((packed)) S2 { char c; };
struct __attribute__((packed)) S3 { char c; short s; };

int main(void) {
  printf("%zu %zu\n", sizeof(struct S1), _Alignof(struct S1));
  printf("%zu %zu\n", sizeof(struct S2), _Alignof(struct S2));
  printf("%zu %zu\n", sizeof(struct S3), _Alignof(struct S3));
  return 0;
}
