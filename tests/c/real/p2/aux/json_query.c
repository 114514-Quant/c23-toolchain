/* json_query.c - path lookup, statistics and printing.
 *
 * Paths are dotted ("server.ports.0"), arrays are indexed by decimal
 * number.  The printer writes compact and indented forms; both are pure
 * functions of the tree, so two runs can never disagree.
 */
#include "json_tool.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static JsonVal *step(JsonVal *v, const char *key, size_t klen) {
  size_t i;
  if (!v)
    return NULL;
  if (v->kind == JSON_OBJECT) {
    for (i = 0; i < v->u.obj.count; i++)
      if (strlen(v->u.obj.members[i].key) == klen &&
          strncmp(v->u.obj.members[i].key, key, klen) == 0)
        return v->u.obj.members[i].val;
    return NULL;
  }
  if (v->kind == JSON_ARRAY) {
    size_t idx = 0;
    if (klen == 0 || klen > 8)
      return NULL;
    for (i = 0; i < klen; i++) {
      if (key[i] < '0' || key[i] > '9')
        return NULL;
      idx = idx * 10 + (size_t)(key[i] - '0');
    }
    return idx < v->u.arr.count ? v->u.arr.items[idx] : NULL;
  }
  return NULL;
}

JsonVal *json_path(JsonVal *v, const char *path) {
  const char *p = path;
  while (*p) {
    const char *dot = strchr(p, '.');
    size_t klen = dot ? (size_t)(dot - p) : strlen(p);
    v = step(v, p, klen);
    if (!v)
      return NULL;
    p = dot ? dot + 1 : p + klen;
  }
  return v;
}

static void walk(const JsonVal *v, JsonStats *st, size_t depth) {
  size_t i;
  st->nodes++;
  if (depth > st->max_depth)
    st->max_depth = depth;
  switch (v->kind) {
  case JSON_OBJECT:
    st->objects++;
    if (v->u.obj.count > st->max_width)
      st->max_width = v->u.obj.count;
    for (i = 0; i < v->u.obj.count; i++)
      walk(v->u.obj.members[i].val, st, depth + 1);
    break;
  case JSON_ARRAY:
    st->arrays++;
    if (v->u.arr.count > st->max_width)
      st->max_width = v->u.arr.count;
    for (i = 0; i < v->u.arr.count; i++)
      walk(v->u.arr.items[i], st, depth + 1);
    break;
  case JSON_STRING:
    st->strings++;
    break;
  case JSON_INT:
    st->ints++;
    break;
  case JSON_BOOL:
    st->flags++;
    break;
  case JSON_NULL:
    st->nulls++;
    break;
  }
}

void json_stats(const JsonVal *v, JsonStats *st) {
  memset(st, 0, sizeof *st);
  if (v)
    walk(v, st, 1);
}

const char *json_escape(const char *s) {
  static char buf[512];
  size_t n = 0;
  for (; *s && n < sizeof buf - 8; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '"' || c == '\\') {
      buf[n++] = '\\';
      buf[n++] = (char)c;
    } else if (c == '\n') {
      buf[n++] = '\\';
      buf[n++] = 'n';
    } else if (c == '\t') {
      buf[n++] = '\\';
      buf[n++] = 't';
    } else if ((c < 0x20) || c == 0x7F) {
      n += (size_t)snprintf(buf + n, 8, "\\u%04x", c);
    } else {
      buf[n++] = (char)c;
    }
  }
  buf[n] = '\0';
  return buf;
}

static void print_compact(const JsonVal *v) {
  size_t i;
  switch (v->kind) {
  case JSON_NULL:
    printf("%s", "null");
    break;
  case JSON_INT:
    printf("%ld", v->u.integer);
    break;
  case JSON_BOOL:
    printf("%s", v->u.flag ? "true" : "false");
    break;
  case JSON_STRING:
    printf("\"%s\"", json_escape(v->u.text));
    break;
  case JSON_ARRAY:
    putchar('[');
    for (i = 0; i < v->u.arr.count; i++) {
      if (i)
        putchar(',');
      print_compact(v->u.arr.items[i]);
    }
    putchar(']');
    break;
  case JSON_OBJECT:
    putchar('{');
    for (i = 0; i < v->u.obj.count; i++) {
      if (i)
        putchar(',');
      printf("\"%s\":", json_escape(v->u.obj.members[i].key));
      print_compact(v->u.obj.members[i].val);
    }
    putchar('}');
    break;
  }
}

void json_print_compact(const JsonVal *v) {
  if (v)
    print_compact(v);
  else
    printf("%s", "null");
  putchar('\n');
}

static void print_pretty(const JsonVal *v, int indent) {
  size_t i;
  int j;
  switch (v->kind) {
  case JSON_ARRAY:
    if (v->u.arr.count == 0) {
      printf("%s", "[]");
      return;
    }
    printf("%s", "[\n");
    for (i = 0; i < v->u.arr.count; i++) {
      for (j = 0; j < indent + 2; j++)
        putchar(' ');
      print_pretty(v->u.arr.items[i], indent + 2);
      printf("%s", i + 1 < v->u.arr.count ? ",\n" : "\n");
    }
    for (j = 0; j < indent - 2; j++)
      putchar(' ');
    putchar(']');
    break;
  case JSON_OBJECT:
    if (v->u.obj.count == 0) {
      printf("%s", "{}");
      return;
    }
    printf("%s", "{\n");
    for (i = 0; i < v->u.obj.count; i++) {
      for (j = 0; j < indent + 2; j++)
        putchar(' ');
      printf("\"%s\": ", json_escape(v->u.obj.members[i].key));
      print_pretty(v->u.obj.members[i].val, indent + 2);
      printf("%s", i + 1 < v->u.obj.count ? ",\n" : "\n");
    }
    for (j = 0; j < indent - 2; j++)
      putchar(' ');
    putchar('}');
    break;
  default:
    print_compact(v);
    break;
  }
}

void json_print_pretty(const JsonVal *v) {
  if (v)
    print_pretty(v, 2);
  else
    printf("%s", "null");
  putchar('\n');
}
