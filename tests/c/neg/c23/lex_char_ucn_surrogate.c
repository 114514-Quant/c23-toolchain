// FEATURES: lang.lex.char-escapes
// MODE: compile-fail
// ORACLE: any
int x = '\U0000D800';
int main(void){return 0;}
