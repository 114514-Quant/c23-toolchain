/* url.c - explicit-FSM URL splitter and frame decoder. */
#include "url.h"

#include <string.h>

/* Transition table: kTrans[state][class] -> next state.
 * U_SCHEME_START is also the error sink: any row entry equal to it that
 * is reached from a non-start state means "reject".  Rows use designated
 * initializers so the table reads like the grammar. */
static const uint8_t kTrans[U_STATE_COUNT][C_CLASS_COUNT] = {
    [U_SCHEME_START] =
        {[C_ALPHA] = U_SCHEME, [C_OTHER] = U_SCHEME_START},
    [U_SCHEME] =
        {
            [C_ALPHA] = U_SCHEME,
            [C_DIGIT] = U_SCHEME,
            [C_COLON] = U_AFTER_COLON,
        },
    [U_AFTER_COLON] = {[C_SLASH] = U_AFTER_SLASH1},
    [U_AFTER_SLASH1] = {[C_SLASH] = U_AUTHORITY},
    [U_AUTHORITY] =
        {
            [C_ALPHA] = U_AUTHORITY,
            [C_DIGIT] = U_AUTHORITY,
            [C_DOT] = U_AUTHORITY,
            [C_COLON] = U_PORT,
            [C_SLASH] = U_PATH,
            [C_QMARK] = U_QUERY,
            [C_HASH] = U_FRAG,
            [C_OTHER] = U_AUTHORITY,
        },
    [U_PORT] =
        {
            [C_DIGIT] = U_PORT,
            [C_SLASH] = U_PATH,
            [C_QMARK] = U_QUERY,
            [C_HASH] = U_FRAG,
        },
    [U_PATH] =
        {
            [C_ALPHA] = U_PATH,
            [C_DIGIT] = U_PATH,
            [C_DOT] = U_PATH,
            [C_SLASH] = U_PATH,
            [C_QMARK] = U_QUERY,
            [C_HASH] = U_FRAG,
            [C_OTHER] = U_PATH,
        },
    [U_QUERY] =
        {
            [C_ALPHA] = U_QUERY,
            [C_DIGIT] = U_QUERY,
            [C_DOT] = U_QUERY,
            [C_COLON] = U_QUERY,
            [C_SLASH] = U_QUERY,
            [C_QMARK] = U_QUERY,
            [C_HASH] = U_FRAG,
            [C_OTHER] = U_QUERY,
        },
    [U_FRAG] =
        {
            [C_ALPHA] = U_FRAG,
            [C_DIGIT] = U_FRAG,
            [C_DOT] = U_FRAG,
            [C_COLON] = U_FRAG,
            [C_SLASH] = U_FRAG,
            [C_QMARK] = U_FRAG,
            [C_HASH] = U_FRAG,
            [C_OTHER] = U_FRAG,
        },
};

int url_class_of(char c) {
  if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))
    return C_ALPHA;
  if (c >= '0' && c <= '9')
    return C_DIGIT;
  switch (c) {
  case '.':
    return C_DOT;
  case ':':
    return C_COLON;
  case '/':
    return C_SLASH;
  case '?':
    return C_QMARK;
  case '#':
    return C_HASH;
  default:
    return C_OTHER;
  }
}

/* Record a slice: begin is remembered, len filled when the component
 * ends.  begin == (size_t)-1 means "component not present". */
struct slice_acc {
  size_t begin;
  size_t end;
};

static void slice_start(struct slice_acc *s, size_t pos) {
  s->begin = pos;
  s->end = pos;
}

static void slice_end(struct slice_acc *s, size_t pos) {
  if (s->begin != (size_t)-1)
    s->end = pos;
}

static void slice_copy(const struct slice_acc *s, struct url_slice *dst) {
  if (s->begin == (size_t)-1) {
    dst->begin = 0;
    dst->len = 0;
  } else {
    dst->begin = s->begin;
    dst->len = s->end - s->begin;
  }
}

int url_parse(const char *in, struct url *u) {
  struct slice_acc scheme = {(size_t)-1, 0}, host = {(size_t)-1, 0},
                   port = {(size_t)-1, 0}, path = {(size_t)-1, 0},
                   query = {(size_t)-1, 0}, frag = {(size_t)-1, 0};
  enum url_state st = U_SCHEME_START;
  size_t i = 0;

  memset(u, 0, sizeof *u);
  for (; in[i] != '\0'; i++) {
    int cls = url_class_of(in[i]);
    enum url_state next = kTrans[st][cls];
    if (next == st && st == U_SCHEME_START && cls != C_ALPHA) {
      u->err_pos = i;
      u->state = st;
      return -1;
    }
    /* record component boundaries on the transitions out of a state */
    if (st == U_SCHEME && next == U_AFTER_COLON) {
      slice_end(&scheme, i);
      slice_start(&host, i + 3);   /* skip "://" */
    } else if (st == U_AUTHORITY && next == U_PORT) {
      slice_end(&host, i);
      slice_start(&port, i + 1);
    } else if (st == U_AUTHORITY && next == U_PATH) {
      slice_end(&host, i);
      slice_start(&path, i);
    } else if (st == U_AUTHORITY && next == U_QUERY) {
      slice_end(&host, i);
      slice_start(&query, i + 1);
    } else if (st == U_AUTHORITY && next == U_FRAG) {
      slice_end(&host, i);
      slice_start(&frag, i + 1);
    } else if (st == U_PORT && next == U_PATH) {
      slice_end(&port, i);
      slice_start(&path, i);
    } else if (st == U_PORT && next == U_QUERY) {
      slice_end(&port, i);
      slice_start(&query, i + 1);
    } else if (st == U_PORT && next == U_FRAG) {
      slice_end(&port, i);
      slice_start(&frag, i + 1);
    } else if (st == U_PATH && next == U_QUERY) {
      slice_end(&path, i);
      slice_start(&query, i + 1);
    } else if (st == U_PATH && next == U_FRAG) {
      slice_end(&path, i);
      slice_start(&frag, i + 1);
    } else if (st == U_QUERY && next == U_FRAG) {
      slice_end(&query, i);
      slice_start(&frag, i + 1);
    } else if (st == U_SCHEME_START && next == U_SCHEME) {
      slice_start(&scheme, i);
    }
    st = next;
    if (st == U_SCHEME_START) {   /* error sink reached */
      u->err_pos = i;
      u->state = st;
      return -1;
    }
  }

  /* close the trailing component */
  switch (st) {
  case U_SCHEME:
    slice_end(&scheme, i);
    break;
  case U_AUTHORITY:
    slice_end(&host, i);
    break;
  case U_PORT:
    slice_end(&port, i);
    break;
  case U_PATH:
    slice_end(&path, i);
    break;
  case U_QUERY:
    slice_end(&query, i);
    break;
  case U_FRAG:
    slice_end(&frag, i);
    break;
  default:
    break;
  }

  u->ok = (st == U_PATH || st == U_QUERY || st == U_FRAG ||
           st == U_AUTHORITY || st == U_PORT);
  u->state = st;
  slice_copy(&scheme, &u->scheme);
  slice_copy(&host, &u->host);
  slice_copy(&port, &u->port);
  slice_copy(&path, &u->path);
  slice_copy(&query, &u->query);
  slice_copy(&frag, &u->frag);
  return u->ok ? 0 : -1;
}

int frame_decode(const uint8_t *in, size_t in_len, struct frame *out,
                 int out_cap, size_t *err_pos) {
  size_t i = 0;
  int n = 0;
  *err_pos = 0;
  while (i < in_len) {
    if (in_len - i < 3) {
      *err_pos = i;
      return -1;                 /* truncated header */
    }
    uint8_t type = in[i];
    size_t len = (size_t)in[i + 1] << 8 | in[i + 2];
    if (len > FRAME_MAX_LEN) {
      *err_pos = i + 1;
      return -1;                 /* oversize length */
    }
    if (in_len - i - 3 < len) {
      *err_pos = i;
      return -1;                 /* truncated payload */
    }
    if (n < out_cap) {
      out[n].type = type;
      out[n].len = len;
      out[n].payload = in + i + 3;
    }
    n++;
    i += 3 + len;
  }
  return n;
}
