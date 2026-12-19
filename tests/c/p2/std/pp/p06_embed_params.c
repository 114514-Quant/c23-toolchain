// FEATURES: pp.embed pp.embed-params
// MODE: pp
// ORACLE: none
static const unsigned char a[] = {
#embed "aux/emb_5.bin" limit(2) prefix(0x,) suffix(,)
};
static const unsigned char b[] = {
#embed "aux/emb_5.bin" limit(10)
};
