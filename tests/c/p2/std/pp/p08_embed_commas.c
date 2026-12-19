// FEATURES: pp.embed pp.embed-params
// MODE: pp
// ORACLE: none
static const unsigned char a[] = {
#embed "aux/emb_abc.bin" prefix(0,1,) suffix(,2,3)
};
