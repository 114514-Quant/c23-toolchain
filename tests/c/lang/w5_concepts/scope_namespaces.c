// FEATURES: lang.lex.identifiers
// MODE: run
// 6.2.3 - tags, members and ordinary identifiers are separate name spaces
struct S { int S; };
int S = 4;
int main(void) {
  struct S s;
  s.S = 5;
  return (s.S + S == 9) ? 0 : 1;
}
