// FEATURES: lang.decl.typedef
// MODE: run
// ORACLE: any
// C23 6.7.8: typedef names are synonyms for their types
#include <stddef.h>
#include <stdio.h>
typedef int count_t;
typedef count_t *count_ptr;
int main(void) {
  count_t c = 7;
  count_ptr p = &c;
  printf("%d\n", c);
  printf("%d\n", (int)*p);
  printf("%zu\n", sizeof(count_t));
  printf("%zu\n", sizeof(count_ptr));
  return 0;
}
