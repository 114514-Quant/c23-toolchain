// FEATURES: lang.prog.multi-file lang.decl.storage-extern
// MODE: run
// CFLAGS: -fPIE -pie
// FILES: aux/pie06_a.c aux/pie06_b.c
// Three objects linked into one static PIE: each object's pointers to its own
// and to the others' globals must all be relocated consistently.
#include <stdio.h>

extern int a_val;
extern int *a_ptr;
extern int b_val;
extern int *b_ptr;
int my_val = 100;
int *my_ptr = &my_val;

int main(void) {
  printf("%d %d %d\n", *my_ptr, *a_ptr, *b_ptr);
  a_val += 1;
  b_val += 2;
  printf("%d %d %d\n", my_val, a_val, b_val);
  printf("%d %d %d\n", a_ptr == &a_val, b_ptr == &b_val, my_ptr == &my_val);
  return 0;
}
