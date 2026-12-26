// FEATURES: pp.has-embed
// ORACLE: none
// __has_embed: __STDC_EMBED_FOUND__ (1) non-empty, __STDC_EMBED_EMPTY__ (2)
// empty, __STDC_EMBED_NOT_FOUND__ (0) missing.
#include <stdio.h>
int main(void) {
#if __has_embed("aux/emb_abc.bin") == __STDC_EMBED_FOUND__
  puts("found");
#else
  puts("bad found");
#endif
#if __has_embed("aux/empty.bin") == __STDC_EMBED_EMPTY__
  puts("empty");
#else
  puts("bad empty");
#endif
#if __has_embed("aux/missing.bin") == __STDC_EMBED_NOT_FOUND__
  puts("missing");
#else
  puts("bad missing");
#endif
  return 0;
}
