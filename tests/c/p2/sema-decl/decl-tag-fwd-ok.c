// FEATURES: lang.decl.tag-scope
// ORACLE: gcc
// A declaration of a tag with no declarator is a forward declaration.
struct S;
union U;
enum E;
struct S { int a; };
union U { int b; float f; };
enum E { EA, EB };
int main(void) {
  struct S s = { 7 };
  union U u;
  enum E e = EB;
  u.b = 3;
  return s.a + (int)u.b + (int)e - 11;
}
