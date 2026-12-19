// FEATURES: lang.func.struct-ret-large lang.decl.struct lang.expr.member
// EXIT: 11
// ORACLE: any
typedef struct { long a, b, c; } L3;
static L3 mk(long a, long b, long c) {
  L3 r = {a, b, c};
  return r;
}
int main(void) {
  L3 r = mk(1, 2, 3);
  return (int)(r.a + r.b + r.c) + 5;
}
