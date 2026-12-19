/* ini_lex.c - line classification and normalisation for the INI toolkit.
 *
 * Real daemons accept a surprising amount of slop in configuration files:
 * trailing whitespace, comments glued to values, quoted strings with
 * embedded '#' and '='.  Everything here is pure string work, no I/O.
 */
#include "ini_tool.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int is_space(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' ||
         c == '\f';
}

static const char *skip_space(const char *p) {
  while (*p && is_space(*p))
    p++;
  return p;
}

static void trim(char *s) {
  size_t n = strlen(s);
  while (n > 0 && is_space(s[n - 1]))
    s[--n] = '\0';
  size_t lead = 0;
  while (s[lead] && is_space(s[lead]))
    lead++;
  if (lead > 0)
    memmove(s, s + lead, n - lead + 1);
}

const char *ini_unquote(const char *v) {
  static char buf[256];
  size_t n = strlen(v);
  if (n >= 2 && v[0] == '"' && v[n - 1] == '"') {
    size_t m = n - 2;
    if (m >= sizeof buf)
      m = sizeof buf - 1;
    memcpy(buf, v + 1, m);
    buf[m] = '\0';
    return buf;
  }
  snprintf(buf, sizeof buf, "%s", v);
  return buf;
}

uint64_t ini_hash(const char *s) {
  uint64_t h = 1469598103934665603ULL;
  while (*s) {
    h ^= (unsigned char)*s++;
    h *= 1099511628211ULL;
  }
  return h;
}

/* Classify one physical line and, when it carries data, split it into the
 * three output buffers.  Returns INI_LINE_BAD for anything unparseable. */
IniLineKind ini_classify_line(const char *line, char *sec_out, size_t sec_cap,
                              char *key_out, size_t key_cap, char *val_out,
                              size_t val_cap) {
  const char *p = skip_space(line);
  if (!*p || *p == '\n')
    return INI_LINE_BLANK;
  if (*p == '#' || *p == ';')
    return INI_LINE_COMMENT;

  if (*p == '[') {
    const char *close = strchr(p, ']');
    if (!close)
      return INI_LINE_BAD;
    size_t n = (size_t)(close - p - 1);
    if (n == 0 || n >= sec_cap)
      return INI_LINE_BAD;
    memcpy(sec_out, p + 1, n);
    sec_out[n] = '\0';
    trim(sec_out);
    if (!*sec_out)
      return INI_LINE_BAD;
    const char *tail = skip_space(close + 1);
    if (*tail && *tail != '#' && *tail != ';' && *tail != '\n')
      return INI_LINE_BAD;
    return INI_LINE_SECTION;
  }

  const char *eq = strchr(p, '=');
  if (!eq || eq == p)
    return INI_LINE_BAD;
  size_t kn = (size_t)(eq - p);
  if (kn >= key_cap)
    return INI_LINE_BAD;
  memcpy(key_out, p, kn);
  key_out[kn] = '\0';
  trim(key_out);
  if (!*key_out)
    return INI_LINE_BAD;

  const char *v = skip_space(eq + 1);
  if (strlen(v) >= val_cap)
    return INI_LINE_BAD;
  size_t vn = strlen(v);
  memcpy(val_out, v, vn + 1);
  trim(val_out);
  /* strip an inline comment only for unquoted values */
  if (val_out[0] != '"') {
    char *hash = strchr(val_out, '#');
    if (hash)
      *hash = '\0';
    char *semi = strchr(val_out, ';');
    if (semi)
      *semi = '\0';
    trim(val_out);
  }
  if (!*val_out)
    return INI_LINE_BAD;
  return INI_LINE_PAIR;
}

IniErr ini_store_add(IniStore *s, const char *sec, const char *key,
                     const char *val, int line) {
  for (size_t i = 0; i < s->count; i++) {
    if (strcmp(s->pairs[i].section, sec) == 0 &&
        strcmp(s->pairs[i].key, key) == 0)
      return INI_ERR_DUP_KEY;
  }
  if (s->count == s->cap) {
    size_t ncap = s->cap ? s->cap * 2 : 16;
    IniPair *np = realloc(s->pairs, ncap * sizeof *np);
    if (!np)
      return INI_ERR_MEMORY;
    s->pairs = np;
    s->cap = ncap;
  }
  IniPair *p = &s->pairs[s->count];
  p->section = malloc(strlen(sec) + 1);
  p->key = malloc(strlen(key) + 1);
  p->value = malloc(strlen(val) + 1);
  if (!p->section || !p->key || !p->value) {
    free(p->section);
    free(p->key);
    free(p->value);
    return INI_ERR_MEMORY;
  }
  strcpy(p->section, sec);
  strcpy(p->key, key);
  strcpy(p->value, val);
  p->line = line;
  s->count++;
  return INI_OK;
}

void ini_store_init(IniStore *s) { s->pairs = NULL; s->count = 0; s->cap = 0; }

void ini_store_free(IniStore *s) {
  for (size_t i = 0; i < s->count; i++) {
    free(s->pairs[i].section);
    free(s->pairs[i].key);
    free(s->pairs[i].value);
  }
  free(s->pairs);
  ini_store_init(s);
}
