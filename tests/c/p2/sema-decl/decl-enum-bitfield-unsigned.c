// FEATURES: lang.decl.enum lang.decl.bitfield
// ORACLE: gcc
// A non-negative enum in a bitfield holds values up to 2^bits - 1.
enum M { M0, M5 = 5, M7 = 7 };
struct B { enum M m : 3; unsigned r : 5; };
int main(void) {
  struct B b = { 0 };
  b.m = M7;
  b.r = 31;
  return (int)b.m == 7 && b.r == 31 ? 0 : 1;
}
