// FEATURES: lang.init.struct lang.init.designated
// MODE: compile-fail
// ORACLE: any
// C23 6.7.10p5: a .identifier designator shall name a member of the structure
// or union type being initialized.
struct S { int a; };
int main(void) {
  struct S s = {.b = 1}; /* no member 'b' in struct S */
  return s.a;
}
