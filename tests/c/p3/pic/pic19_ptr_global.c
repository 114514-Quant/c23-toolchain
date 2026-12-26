// FEATURES: lang.prog.multi-file lang.expr.addr-deref
// MODE: run
// CFLAGS: -fPIC
// FILES: aux/pic19_slots.c
#include <stdio.h>
extern int slot1, slot2;
extern int *cursor;
int main(void) {
  printf("%d\n", *cursor);
  cursor = &slot2;
  printf("%d\n", *cursor);
  *cursor = 33;
  printf("%d %d\n", slot1, slot2);
  return 0;
}
