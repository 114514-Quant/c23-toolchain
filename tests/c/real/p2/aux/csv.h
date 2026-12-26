/* csv.h - small RFC-4180-flavoured CSV line parser.
 *
 * Parses one line at a time into fields.  Quoted fields may contain
 * commas and escaped quotes ("" -> "); CRLF and bare CR are stripped.
 * Fields are returned as (begin, len) slices into a caller-provided
 * unescape buffer, so no allocation happens here.
 */
#ifndef CSV_H
#define CSV_H

#include <stddef.h>

#define CSV_MAX_FIELDS 16
#define CSV_FIELD_MAX  128

/* Field slice: bytes [begin, begin+len) inside the unescape buffer. */
struct csv_field {
  const char *begin;
  size_t len;
};

/* Parse states, exposed for diagnostics. */
enum csv_state {
  CSV_ST_FIELD_START = 0,
  CSV_ST_UNQUOTED,
  CSV_ST_QUOTED,
  CSV_ST_QUOTE_IN_QUOTED,
  CSV_ST_AFTER_QUOTE
};

struct csv_parser {
  enum csv_state state;        /* state at the point of failure */
  size_t err_col;              /* column (0-based) of the failure */
};

/* Parse one NUL-terminated line.  Unescaped field bytes are copied to
 * buf (bufsz) and slices are stored in fields[0..count).  Returns the
 * field count (>= 0) or a negative error:
 *   -1  field longer than CSV_FIELD_MAX
 *   -2  too many fields
 *   -3  unterminated quoted field
 *   -4  stray quote inside unquoted field
 * On error, p->state and p->err_col describe where it stopped.
 */
int csv_parse_line(struct csv_parser *p, const char *line, char *buf,
                   size_t bufsz, struct csv_field *fields);

/* Convert a field to a long long.  Returns 0 on success, -1 on garbage,
 * -2 on overflow.  *out is written only on success. */
int csv_field_llong(const struct csv_field *f, long long *out);

#endif
