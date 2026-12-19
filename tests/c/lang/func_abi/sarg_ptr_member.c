// FEATURES: lang.func.struct-arg lang.decl.struct lang.expr.member lang.stmt.for
// ORACLE: any
#include <stdio.h>
typedef struct { const char *name; int len; } Named;
static int check(Named x) {
  int n = 0;
  for (const char *p = x.name; *p; p++) n++;
  return n == x.len;
}
static Named mk(const char *s, int len) {
  Named r = {s, len};
  return r;
}
int main(void) {
  Named a = {"hi", 2};
  Named b = mk("abc", 3);
  printf("%d %d\n", check(a), check(b));
  printf("%s %s\n", a.name, b.name);
  return 0;
}
