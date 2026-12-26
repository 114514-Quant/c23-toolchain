/* json_tool.h - shared interface of the JSON inspection tool.
 *
 * A deliberately small JSON model: objects, arrays, strings, integers,
 * booleans and null.  Doubles are left out on purpose - the tool is for
 * configuration and log inspection, where integers are enough, and the
 * printer never has to guess about formatting.
 */
#ifndef JSON_TOOL_H
#define JSON_TOOL_H

#include <stddef.h>

typedef enum {
  JSON_NULL,
  JSON_BOOL,
  JSON_INT,
  JSON_STRING,
  JSON_ARRAY,
  JSON_OBJECT
} JsonKind;

typedef struct JsonVal JsonVal;

typedef struct {
  char *key;
  JsonVal *val;
} JsonMember;

typedef struct {
  JsonVal **items;
  size_t count, cap;
} JsonList;

struct JsonVal {
  JsonKind kind;
  union {
    long integer;
    int flag;                /* JSON_BOOL: 0 or 1 */
    char *text;              /* JSON_STRING, NUL-terminated */
    struct {                 /* JSON_OBJECT */
      JsonMember *members;
      size_t count, cap;
    } obj;
    JsonList arr;            /* JSON_ARRAY */
  } u;
};

/* Parse one JSON document.  Returns NULL and fills err/errpos on failure. */
JsonVal *json_parse(const char *src, const char **err, int *errpos);
void json_free(JsonVal *v);

/* Path query: "a.b.0.c" walks objects by key and arrays by index.
 * Returns NULL when any step is missing. */
JsonVal *json_path(JsonVal *v, const char *path);

/* Statistics gathered by a single walk. */
typedef struct {
  size_t nodes, objects, arrays, strings, ints, flags, nulls;
  size_t max_depth, max_width;
} JsonStats;

void json_stats(const JsonVal *v, JsonStats *st);

/* Printer: compact and indented forms, both deterministic. */
void json_print_compact(const JsonVal *v);
void json_print_pretty(const JsonVal *v);

/* Escape one string the way JSON requires; returns a static buffer. */
const char *json_escape(const char *s);

#endif
