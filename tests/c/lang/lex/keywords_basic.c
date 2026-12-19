// FEATURES: lang.lex.keywords
// ORACLE: any
#include <stdio.h>
#include <stdlib.h>
static int g = 1;
typedef struct S { int a; } S;
union U { int i; long l; };
enum E { E0, E1 };
_Noreturn void die(void) { exit(1); }
int main(void) {
  auto int a = 1;
  register int r = 2;
  const volatile int cv = 3;
  unsigned long ul = 4;
  signed short ss = 5;
  extern int g;
  _Static_assert(1, "ok");
  int arr[_Alignof(long)];
  _Bool ok = 1;
  switch (a) { case 1: break; default: break; }
  do { a++; } while (0);
  for (int i = 0; i < 1; i++) { continue; }
  while (0) { break; }
  if (a == 2) { } else { goto done; }
done:
  printf("%d %d %d %d\n", a, r, cv, (int)sizeof(arr));
  printf("%d %d %d\n", (int)sizeof(S), (int)sizeof(union U), E1);
  printf("%d %d\n", (int)ok, g);
  return 0;
}
