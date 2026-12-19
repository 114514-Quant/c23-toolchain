// FEATURES: lang.lex.keywords
// MODE: compile-fail
// C23 6.4.1p2: restrict is a keyword and shall not be used as an identifier.
int main(void) {
  int restrict = 1;
  return restrict;
}
