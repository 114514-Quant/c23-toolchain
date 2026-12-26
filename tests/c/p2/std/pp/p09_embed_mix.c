// FEATURES: pp.embed pp.embed-params
// MODE: pp
// ORACLE: none
static const unsigned char a[] = {
#embed "aux/emb_abc.bin" prefix(0xEF,0xBB,0xCC,) suffix(,)
};
static const unsigned char b[] = {
#embed "aux/emb_5.bin" limit(3) if_empty(7)
};
