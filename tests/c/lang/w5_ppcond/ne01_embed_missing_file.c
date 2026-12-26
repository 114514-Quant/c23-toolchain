// FEATURES: pp.embed
// MODE: compile-fail
// ORACLE: none
// C23 6.10.9: a failed resource search is diagnosed
#embed "aux/definitely_missing_w5.bin"
int main(void){return 0;}
