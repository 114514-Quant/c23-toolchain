// FEATURES: lang.lex.char-escapes
// MODE: compile-fail
// ORACLE: any
int x = '\u{}';
int main(void){return 0;}
