// FEATURES: pp.embed pp.embed-params
// MODE: pp
// ORACLE: none
static const unsigned char a[] = {
#embed "aux/empty.bin" if_empty(0)
};
static const unsigned char b[] = {
#embed "aux/empty.bin" prefix(1) suffix(2) if_empty(9)
};
