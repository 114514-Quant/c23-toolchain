// FEATURES: lang.init.string-array lang.lex.string-prefix
// MODE: compile-fail
// ORACLE: any
// C23 6.7.10p16: an array of char type shall not be initialized by a wide
// string literal (element types are not compatible).
int main(void) {
  char s[] = L"ab"; /* wide string literal into char array */
  return s[0];
}
