// FEATURES: lang.gnu.attribute lang.gnu.attr-packed
// ORACLE: any
struct __attribute__((packed)) P { char c; int i; };
struct Q { char c; int i __attribute__((unused)); };
int main(void) {
  struct P p;
  struct Q q;
  p.c = 1; p.i = 2;
  q.c = 3; q.i = 4;
  return (p.i == 2 && q.i == 4) ? 0 : 1;
}
