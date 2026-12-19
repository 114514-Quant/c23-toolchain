// FEATURES: pp.embed-params
// MODE: compile-fail
// ORACLE: none
// C23 6.10.9.1: limit requires a parenthesized constant expression
#embed "aux/bytes3.bin" limit
int main(void){return 0;}
