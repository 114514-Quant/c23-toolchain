// FEATURES: pp.embed
// MODE: pp
// ORACLE: none
static const unsigned char a[] = {
#embed "aux/emb_abc.bin"
};
int s = sizeof a;
