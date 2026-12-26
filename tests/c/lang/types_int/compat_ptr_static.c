// FEATURES: lang.type.compat
// MODE: compile
#include <stddef.h>
int *pi;
void *pv;
typedef int Arr3[3];
Arr3 *pa;
int (*pb)[3]; /* same type as Arr3* via typedef */
extern int (*par)[4];
int (*par)[4];
_Static_assert(sizeof(*pa) == 12, "");
_Static_assert(sizeof(*par) == 16, "");

int main(void) {
  pv = pi;   /* int* converts to void* */
  pb = pa;   /* compatible pointer types */
  return 0;
}
