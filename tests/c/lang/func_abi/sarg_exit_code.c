// FEATURES: lang.func.struct-arg lang.decl.struct lang.expr.member
// EXIT: 3
// ORACLE: any
typedef struct { int a, b; } P;
typedef struct { long x, y, z; } L3;
static int use(P p, L3 l) { return p.a + p.b + (int)(l.x + l.y + l.z); }
int main(void) {
  P p = {1, 2};
  L3 l = {10, 20, 30};
  return use(p, l) - 60;
}
