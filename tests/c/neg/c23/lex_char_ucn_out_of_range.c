// FEATURES: lang.lex.char-escapes
// MODE: compile-fail
// ORACLE: any
int x = '\U00110000';
int main(void){return 0;}
