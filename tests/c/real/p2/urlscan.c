/* urlscan.c - driver: split URLs with the FSM parser, decode frames.
 *
 * Prints the component table for a set of URLs (including malformed
 * ones with their error offsets), then decodes a byte stream of
 * length-prefixed frames and checks the truncation paths.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "aux/url.h"

// FEATURES: lang.prog.real-c11 lang.prog.multi-file lang.prog.data-structures lang.prog.text lang.std.c11-mode lang.decl.struct lang.decl.enum lang.decl.array-declarator lang.stmt.switch lang.stmt.for lang.expr.pointer-arith lang.func.func-pointer-call
// FEATURES-END

// CFLAGS: -std=c11
// FILES: aux/url.c

static const char *const kUrls[] = {
    "https://example.com:8080/a/b?q=1&r=2#top",
    "http://host/path",
    "ftp://files.example.org/pub/readme.txt",
    "https://a.b.c/d#frag-only",
    "https://h:99?q",
    "1https://bad",              /* scheme must start with alpha */
    "https:/one-slash",          /* missing second slash */
    "https://h:notaport/",       /* port must be digits */
    "",
};

static void print_url(const char *in) {
  struct url u;
  int rc = url_parse(in, &u);
  if (rc != 0) {
    printf("ERR  %-42s at=%u state=%d\n", in, (unsigned)u.err_pos,
           (int)u.state);
    return;
  }
  printf("OK   %-42s scheme=%.*s host=%.*s", in, (int)u.scheme.len,
         in + u.scheme.begin, (int)u.host.len, in + u.host.begin);
  if (u.port.len)
    printf(" port=%.*s", (int)u.port.len, in + u.port.begin);
  if (u.path.len)
    printf(" path=%.*s", (int)u.path.len, in + u.path.begin);
  if (u.query.len)
    printf(" query=%.*s", (int)u.query.len, in + u.query.begin);
  if (u.frag.len)
    printf(" frag=%.*s", (int)u.frag.len, in + u.frag.begin);
  printf("\n");
}

/* Count frames of each type in a decoded stream. */
static void frame_report(const struct frame *f, int n) {
  int counts[4] = {0};
  size_t bytes = 0;
  for (int i = 0; i < n; i++) {
    if (f[i].type < 4)
      counts[f[i].type]++;
    bytes += f[i].len;
  }
  printf("frames=%d bytes=%u", n, (unsigned)bytes);
  for (int t = 0; t < 4; t++)
    printf(" t%d=%d", t, counts[t]);
  printf("\n");
}

int main(void) {
  for (int i = 0; i < (int)(sizeof kUrls / sizeof kUrls[0]); i++)
    print_url(kUrls[i]);

  /* Frame stream: two complete frames, then a truncated one. */
  static const uint8_t stream[] = {
      0x01, 0x00, 0x03, 'a', 'b', 'c',
      0x02, 0x00, 0x00,             /* empty payload */
      0x03, 0x00, 0x05, 'x', 'y',   /* payload cut short */
  };
  struct frame fr[8];
  size_t err = 999;
  int n = frame_decode(stream, sizeof stream, fr, 8, &err);
  printf("truncated: n=%d err=%u\n", n, (unsigned)err);
  frame_report(fr, n < 0 ? 2 : n);

  /* Oversize length field. */
  static const uint8_t big[] = {0x01, 0x40, 0x00, 'z'};
  n = frame_decode(big, sizeof big, fr, 8, &err);
  printf("oversize: n=%d err=%u\n", n, (unsigned)err);

  /* Clean stream round trip. */
  static const uint8_t clean[] = {
      0x00, 0x00, 0x01, 'Q',
      0x01, 0x00, 0x02, 'a', 'b',
  };
  n = frame_decode(clean, sizeof clean, fr, 8, &err);
  printf("clean: n=%d err=%u\n", n, (unsigned)err);
  frame_report(fr, n);

  /* URL checks: the good ones parse, the bad ones fail at the right byte. */
  {
    struct url u;
    int good = 0, bad = 0;
    for (int i = 0; i < 5; i++)
      if (url_parse(kUrls[i], &u) == 0 && u.host.len > 0)
        good++;
    if (url_parse(kUrls[5], &u) == 0 || u.err_pos != 0)
      bad++;
    if (url_parse(kUrls[6], &u) == 0 || u.err_pos != 7)
      bad++;
    if (url_parse(kUrls[7], &u) == 0 || u.err_pos != 10)
      bad++;
    printf("url checks: good=%d bad=%d\n", good, bad);
  }
  return 0;
}
