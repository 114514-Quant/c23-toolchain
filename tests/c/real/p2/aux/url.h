/* url.h - FSM-driven URL splitter and length-prefixed frame decoder.
 *
 * The URL parser walks an explicit transition table (states x character
 * classes) and records component slices as offsets into the input, so
 * nothing is copied or modified.  The frame decoder reads a stream of
 * [type:1][len:2 BE][payload] frames and reports truncation exactly.
 */
#ifndef URL_H
#define URL_H

#include <stddef.h>
#include <stdint.h>

/* Parser states, in walk order. */
enum url_state {
  U_SCHEME_START = 0,
  U_SCHEME,
  U_AFTER_COLON,
  U_AFTER_SLASH1,
  U_AUTHORITY,
  U_PORT,
  U_PATH,
  U_QUERY,
  U_FRAG,
  U_STATE_COUNT
};

/* Character classes the transition table is indexed by. */
enum url_class {
  C_ALPHA = 0,
  C_DIGIT,
  C_DOT,
  C_COLON,
  C_SLASH,
  C_QMARK,
  C_HASH,
  C_OTHER,
  C_CLASS_COUNT
};

enum { URL_MAX_ERR = 64 };

struct url_slice {
  size_t begin, len;
};

struct url {
  struct url_slice scheme, host, port, path, query, frag;
  int ok;                      /* 1 if the whole URL parsed */
  enum url_state state;        /* state at stop (or failure) */
  size_t err_pos;              /* byte offset of the failure */
};

/* Character class of c (ASCII only). */
int url_class_of(char c);

/* Parse a NUL-terminated URL; returns 0 on success, -1 on error. */
int url_parse(const char *in, struct url *u);

/* Frame: one decoded length-prefixed record. */
struct frame {
  uint8_t type;
  size_t len;                  /* payload length */
  const uint8_t *payload;      /* points into the input stream */
};

enum { FRAME_MAX_LEN = 4096 };

/* Decode frames from a byte stream.  Returns the number of complete
 * frames stored in out (out_cap), or -1 with *err_pos at the problem. */
int frame_decode(const uint8_t *in, size_t in_len, struct frame *out,
                 int out_cap, size_t *err_pos);

#endif
