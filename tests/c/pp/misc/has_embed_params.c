// FEATURES: pp.has-embed pp.embed-params
// ORACLE: none
// __has_embed with a supported parameter reports FOUND for a non-empty resource
#include <stdio.h>
int main(void) {
#if __has_embed("aux/emb_abc.bin" limit(2)) == __STDC_EMBED_FOUND__
  puts("params found");
#else
  puts("bad params");
#endif
#if __has_embed("aux/missing.bin" limit(2)) == __STDC_EMBED_NOT_FOUND__
  puts("params missing");
#else
  puts("bad params missing");
#endif
  return 0;
}
