/* json_parse.c - recursive-descent JSON parser.
 *
 * The parser owns the cursor: every helper takes the position by pointer
 * so failures can be attributed to an exact offset.  Whitespace is
 * skipped between tokens only, exactly as RFC 8259 requires.
 */
#include "json_tool.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  const char *src;
  size_t pos;
  const char *err;
} Parser;

static void skip_ws(Parser *p) {
  while (p->src[p->pos] == ' ' || p->src[p->pos] == '\t' ||
         p->src[p->pos] == '\n' || p->src[p->pos] == '\r')
    p->pos++;
}

static JsonVal *parse_value(Parser *p);

static JsonVal *node_new(JsonKind k) {
  JsonVal *v = calloc(1, sizeof *v);
  if (v)
    v->kind = k;
  return v;
}

void json_free(JsonVal *v) {
  size_t i;
  if (!v)
    return;
  switch (v->kind) {
  case JSON_STRING:
    free(v->u.text);
    break;
  case JSON_ARRAY:
    for (i = 0; i < v->u.arr.count; i++)
      json_free(v->u.arr.items[i]);
    free(v->u.arr.items);
    break;
  case JSON_OBJECT:
    for (i = 0; i < v->u.obj.count; i++) {
      free(v->u.obj.members[i].key);
      json_free(v->u.obj.members[i].val);
    }
    free(v->u.obj.members);
    break;
  default:
    break;
  }
  free(v);
}

static char *parse_string_raw(Parser *p) {
  size_t cap = 16, n = 0;
  char *out;
  if (p->src[p->pos] != '"') {
    p->err = "expected string";
    return NULL;
  }
  p->pos++;
  out = malloc(cap);
  if (!out) {
    p->err = "out of memory";
    return NULL;
  }
  while (p->src[p->pos] && p->src[p->pos] != '"') {
    char c = p->src[p->pos++];
    if (c == '\\') {
      char e = p->src[p->pos++];
      switch (e) {
      case 'n': c = '\n'; break;
      case 't': c = '\t'; break;
      case 'r': c = '\r'; break;
      case 'b': c = '\b'; break;
      case 'f': c = '\f'; break;
      case '/': c = '/'; break;
      case '"': c = '"'; break;
      case '\\': c = '\\'; break;
      case 'u': { /* \uXXXX: keep only the BMP range that maps to ASCII */
        int i, code = 0;
        for (i = 0; i < 4; i++) {
          char h = p->src[p->pos++];
          code = code * 16 + (h <= '9' ? h - '0' : (h | 32) - 'a' + 10);
        }
        c = code < 128 ? (char)code : '?';
        break;
      }
      default:
        free(out);
        p->err = "bad escape";
        return NULL;
      }
    }
    if (n + 1 >= cap) {
      cap *= 2;
      {
        char *bigger = realloc(out, cap);
        if (!bigger) {
          free(out);
          p->err = "out of memory";
          return NULL;
        }
        out = bigger;
      }
    }
    out[n++] = c;
  }
  if (p->src[p->pos] != '"') {
    free(out);
    p->err = "unterminated string";
    return NULL;
  }
  p->pos++;
  out[n] = '\0';
  return out;
}

static JsonVal *parse_number(Parser *p) {
  long v = 0;
  int neg = 0;
  JsonVal *node;
  if (p->src[p->pos] == '-') {
    neg = 1;
    p->pos++;
  }
  if (p->src[p->pos] < '0' || p->src[p->pos] > '9') {
    p->err = "bad number";
    return NULL;
  }
  while (p->src[p->pos] >= '0' && p->src[p->pos] <= '9') {
    v = v * 10 + (p->src[p->pos] - '0');
    p->pos++;
  }
  /* fractions and exponents are rejected: the tool is integer-only */
  if (p->src[p->pos] == '.' || p->src[p->pos] == 'e' ||
      p->src[p->pos] == 'E') {
    p->err = "only integers supported";
    return NULL;
  }
  node = node_new(JSON_INT);
  if (!node) {
    p->err = "out of memory";
    return NULL;
  }
  node->u.integer = neg ? -v : v;
  return node;
}

static JsonVal *parse_value(Parser *p) {
  JsonVal *v;
  skip_ws(p);
  switch (p->src[p->pos]) {
  case '{': {
    v = node_new(JSON_OBJECT);
    if (!v) {
      p->err = "out of memory";
      return NULL;
    }
    p->pos++;
    skip_ws(p);
    if (p->src[p->pos] == '}') {
      p->pos++;
      return v;
    }
    for (;;) {
      char *key;
      JsonVal *item;
      skip_ws(p);
      key = parse_string_raw(p);
      if (!key) {
        json_free(v);
        return NULL;
      }
      skip_ws(p);
      if (p->src[p->pos] != ':') {
        free(key);
        json_free(v);
        p->err = "expected ':'";
        return NULL;
      }
      p->pos++;
      item = parse_value(p);
      if (!item) {
        free(key);
        json_free(v);
        return NULL;
      }
      if (v->u.obj.count == v->u.obj.cap) {
        size_t ncap = v->u.obj.cap ? v->u.obj.cap * 2 : 8;
        JsonMember *nm = realloc(v->u.obj.members, ncap * sizeof *nm);
        if (!nm) {
          free(key);
          json_free(item);
          json_free(v);
          p->err = "out of memory";
          return NULL;
        }
        v->u.obj.members = nm;
        v->u.obj.cap = ncap;
      }
      v->u.obj.members[v->u.obj.count].key = key;
      v->u.obj.members[v->u.obj.count].val = item;
      v->u.obj.count++;
      skip_ws(p);
      if (p->src[p->pos] == ',') {
        p->pos++;
        continue;
      }
      if (p->src[p->pos] == '}') {
        p->pos++;
        return v;
      }
      p->err = "expected ',' or '}'";
      json_free(v);
      return NULL;
    }
  }
  case '[': {
    v = node_new(JSON_ARRAY);
    if (!v) {
      p->err = "out of memory";
      return NULL;
    }
    p->pos++;
    skip_ws(p);
    if (p->src[p->pos] == ']') {
      p->pos++;
      return v;
    }
    for (;;) {
      JsonVal *item = parse_value(p);
      if (!item) {
        json_free(v);
        return NULL;
      }
      if (v->u.arr.count == v->u.arr.cap) {
        size_t ncap = v->u.arr.cap ? v->u.arr.cap * 2 : 8;
        JsonVal **ni = realloc(v->u.arr.items, ncap * sizeof *ni);
        if (!ni) {
          json_free(item);
          json_free(v);
          p->err = "out of memory";
          return NULL;
        }
        v->u.arr.items = ni;
        v->u.arr.cap = ncap;
      }
      v->u.arr.items[v->u.arr.count++] = item;
      skip_ws(p);
      if (p->src[p->pos] == ',') {
        p->pos++;
        continue;
      }
      if (p->src[p->pos] == ']') {
        p->pos++;
        return v;
      }
      p->err = "expected ',' or ']'";
      json_free(v);
      return NULL;
    }
  }
  case '"': {
    char *s = parse_string_raw(p);
    if (!s)
      return NULL;
    v = node_new(JSON_STRING);
    if (!v) {
      free(s);
      p->err = "out of memory";
      return NULL;
    }
    v->u.text = s;
    return v;
  }
  case 't':
    if (strncmp(p->src + p->pos, "true", 4) == 0) {
      p->pos += 4;
      v = node_new(JSON_BOOL);
      if (v)
        v->u.flag = 1;
      return v;
    }
    p->err = "bad literal";
    return NULL;
  case 'f':
    if (strncmp(p->src + p->pos, "false", 5) == 0) {
      p->pos += 5;
      return node_new(JSON_BOOL);
    }
    p->err = "bad literal";
    return NULL;
  case 'n':
    if (strncmp(p->src + p->pos, "null", 4) == 0) {
      p->pos += 4;
      return node_new(JSON_NULL);
    }
    p->err = "bad literal";
    return NULL;
  case '-':
  case '0': case '1': case '2': case '3': case '4':
  case '5': case '6': case '7': case '8': case '9':
    return parse_number(p);
  default:
    p->err = "unexpected character";
    return NULL;
  }
}

JsonVal *json_parse(const char *src, const char **err, int *errpos) {
  Parser p;
  JsonVal *v;
  p.src = src;
  p.pos = 0;
  p.err = NULL;
  v = parse_value(&p);
  if (v) {
    skip_ws(&p);
    if (p.src[p.pos]) {
      json_free(v);
      v = NULL;
      p.err = "trailing data";
    }
  }
  *err = p.err;
  *errpos = (int)p.pos;
  return v;
}
