/* ini_tool.h - shared interface of the INI configuration toolkit.
 *
 * The toolkit parses the classic "section / key = value" format used by
 * most Unix daemons: comments start with '#' or ';', values may be quoted,
 * and keys live in the most recently declared [section].  The store keeps
 * every key in declaration order so that dumps are reproducible.
 */
#ifndef INI_TOOL_H
#define INI_TOOL_H

#include <stddef.h>
#include <stdint.h>

/* Result codes shared by the lexer, the store and the driver. */
typedef enum {
  INI_OK = 0,
  INI_ERR_MEMORY,        /* allocation failed                        */
  INI_ERR_NO_SECTION,    /* key before any [section]                 */
  INI_ERR_BAD_LINE,      /* line is neither comment, section nor k=v */
  INI_ERR_DUP_KEY,       /* same key twice in one section            */
  INI_ERR_UNKNOWN_KEY,   /* lookup of a key that was never defined   */
  INI_ERR_BAD_VALUE,     /* value cannot be converted to the type    */
  INI_ERR_RANGE          /* integer value out of the requested range */
} IniErr;

/* One parsed "key = value" pair.  Raw text is normalised on insert:
 * surrounding whitespace and one level of double quotes are removed. */
typedef struct {
  char *section;
  char *key;
  char *value;
  int line;              /* 1-based source line, for diagnostics */
} IniPair;

typedef struct {
  IniPair *pairs;
  size_t count;
  size_t cap;
} IniStore;

void ini_store_init(IniStore *s);
void ini_store_free(IniStore *s);
IniErr ini_store_add(IniStore *s, const char *sec, const char *key,
                     const char *val, int line);

/* Lookups: none of them print, they only report through the result code. */
int ini_has(const IniStore *s, const char *sec, const char *key);
IniErr ini_get_str(const IniStore *s, const char *sec, const char *key,
                   const char **out);
IniErr ini_get_int(const IniStore *s, const char *sec, const char *key,
                   long lo, long hi, long *out);
IniErr ini_get_flag(const IniStore *s, const char *sec, const char *key,
                    int *out);

/* Line classification used by the lexer (exported for the unit driver). */
typedef enum { INI_LINE_BLANK, INI_LINE_COMMENT, INI_LINE_SECTION,
               INI_LINE_PAIR, INI_LINE_BAD } IniLineKind;

IniLineKind ini_classify_line(const char *line, char *sec_out, size_t sec_cap,
                              char *key_out, size_t key_cap, char *val_out,
                              size_t val_cap);

/* Normalise a value: strip one level of surrounding double quotes. */
const char *ini_unquote(const char *v);

/* Deterministic 64-bit FNV-1a, used for the change-detector checksum. */
uint64_t ini_hash(const char *s);

#endif /* INI_TOOL_H */
