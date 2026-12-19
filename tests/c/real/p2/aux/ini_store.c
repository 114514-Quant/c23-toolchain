/* ini_store.c - typed accessors over the raw pair list.
 *
 * Configuration readers want three things: strings, integers with range
 * checks, and flags spelled the way daemons spell them (1/0, yes/no,
 * on/off, true/false).  Flag lookup is case-insensitive.
 */
#include "ini_tool.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static long parse_long(const char *s, int *ok) {
  int neg = 0;
  const char *p = s;
  if (*p == '+' || *p == '-') {
    neg = *p == '-';
    p++;
  }
  if (!*p) {
    *ok = 0;
    return 0;
  }
  long v = 0;
  for (; *p; p++) {
    if (*p < '0' || *p > '9') {
      *ok = 0;
      return 0;
    }
    if (v > (2147483647L - (*p - '0')) / 10L) {
      *ok = 0;
      return 0;
    }
    v = v * 10 + (*p - '0');
  }
  *ok = 1;
  return neg ? -v : v;
}

static char lower_ascii(char c) {
  return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c;
}

static int eq_ci(const char *a, const char *b) {
  while (*a && *b) {
    if (lower_ascii(*a) != lower_ascii(*b))
      return 0;
    a++;
    b++;
  }
  return *a == '\0' && *b == '\0';
}

static int find_from(const IniStore *s, const char *sec, const char *key) {
  for (size_t i = 0; i < s->count; i++)
    if (strcmp(s->pairs[i].section, sec) == 0 &&
        strcmp(s->pairs[i].key, key) == 0)
      return (int)i;
  return -1;
}

int ini_has(const IniStore *s, const char *sec, const char *key) {
  return find_from(s, sec, key) >= 0;
}

IniErr ini_get_str(const IniStore *s, const char *sec, const char *key,
                   const char **out) {
  int i = find_from(s, sec, key);
  if (i < 0)
    return INI_ERR_UNKNOWN_KEY;
  *out = s->pairs[i].value;
  return INI_OK;
}

IniErr ini_get_int(const IniStore *s, const char *sec, const char *key,
                   long lo, long hi, long *out) {
  int i = find_from(s, sec, key);
  if (i < 0)
    return INI_ERR_UNKNOWN_KEY;
  int ok = 0;
  long v = parse_long(s->pairs[i].value, &ok);
  if (!ok)
    return INI_ERR_BAD_VALUE;
  if (v < lo || v > hi)
    return INI_ERR_RANGE;
  *out = v;
  return INI_OK;
}

IniErr ini_get_flag(const IniStore *s, const char *sec, const char *key,
                    int *out) {
  int i = find_from(s, sec, key);
  if (i < 0)
    return INI_ERR_UNKNOWN_KEY;
  const char *v = s->pairs[i].value;
  if (eq_ci(v, "1") || eq_ci(v, "yes") || eq_ci(v, "on") || eq_ci(v, "true")) {
    *out = 1;
    return INI_OK;
  }
  if (eq_ci(v, "0") || eq_ci(v, "no") || eq_ci(v, "off") ||
      eq_ci(v, "false")) {
    *out = 0;
    return INI_OK;
  }
  return INI_ERR_BAD_VALUE;
}
