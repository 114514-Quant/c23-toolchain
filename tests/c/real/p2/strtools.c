/* strtools.c - driver: GNU-extension flavored string toolkit.
 *
 * Exercises GNU C extensions the toolchain must accept in gnu11 mode:
 * __attribute__((unused)), statement expressions, and case ranges.
 * The toolkit itself is a tiny fixed-capacity string builder plus a
 * tokenizer with a dispatch table.
 */
#include <stdio.h>
#include <string.h>

#include "aux/strtool.h"

// FEATURES: lang.prog.real-c11 lang.prog.multi-file lang.prog.text lang.gnu.attribute lang.gnu.stmt-expr lang.std.gnu-ext-pre23 lang.decl.struct lang.decl.enum lang.stmt.switch lang.stmt.goto
// FEATURES-END

// CFLAGS: -std=gnu11
// FILES: aux/strtool.c

__attribute__((unused)) static const char kToolName[] = "strtools";

static void dump_builder(const char *tag, const struct sbuf *b) {
  printf("%s: len=%zu cap=%zu [%s]\n", tag, sbuf_len(b), b->cap, b->buf);
}

/* Debug helper kept for development; the attribute silences -Wunused. */
__attribute__((unused)) static void dump_raw(const struct sbuf *b) {
  for (size_t i = 0; i < b->len; i++)
    putchar(b->buf[i] >= 32 && b->buf[i] < 127 ? b->buf[i] : '.');
  putchar('\n');
}

int main(void) {
  struct sbuf b;
  sbuf_init(&b);

  /* append / printf-style append */
  sbuf_append(&b, "hello");
  sbuf_appendf(&b, ", %s #%d!", "world", 7);
  dump_builder("after appends", &b);

  /* statement expression: append, then take the new length as the value */
  int grew = ({ sbuf_append(&b, " more"); sbuf_len(&b); });
  printf("grew to %d\n", grew);
  dump_builder("after stmt-expr", &b);

  /* tokenizer with a case-range dispatch */
  const char *text = "alpha, beta;gamma 42 delta";
  struct tok t;
  tok_init(&t, text, ",; ");
  int kinds[TK_KIND_COUNT] = {0};
  while (tok_next(&t)) {
    switch (tok_kind(&t)) {
    case TK_WORD ... TK_NUM:      /* GNU case range */
      kinds[tok_kind(&t)]++;
      break;
    case TK_OTHER:
      kinds[TK_OTHER]++;
      break;
    default:
      goto done;                  /* defensive: impossible kind */
    }
  }
done:
  printf("kinds: word=%d num=%d other=%d\n", kinds[TK_WORD], kinds[TK_NUM],
         kinds[TK_OTHER]);

  /* overflow path: append beyond capacity must fail cleanly */
  struct sbuf tiny;
  sbuf_init(&tiny);
  int rc = 0;
  for (int i = 0; i < 12 && rc == 0; i++)
    rc = sbuf_append(&tiny, "0123456789");
  printf("tiny: rc=%d len=%zu\n", rc, sbuf_len(&tiny));
  sbuf_free(&tiny);
  sbuf_free(&b);
  (void)kToolName;
  return 0;
}
