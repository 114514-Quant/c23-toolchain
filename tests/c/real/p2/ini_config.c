/* ini_config.c - driver of the INI configuration toolkit.
 *
 * Parses a daemon-style configuration text, reports the errors a real
 * config loader would report (with line numbers), then runs the typed
 * lookups a daemon would do at startup and prints the effective
 * configuration in a canonical form.
 */
// FEATURES: lang.prog.real-c11 lang.prog.multi-file lang.prog.text lang.prog.data-structures lang.std.c11-mode lang.decl.struct lang.decl.enum lang.stmt.switch lang.init.designated lang.expr.relational
// CFLAGS: -std=c11
// ORACLE: gcc
// FILES: aux/ini_lex.c aux/ini_store.c
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aux/ini_tool.h"

/* The fixture: a deliberately imperfect configuration file. */
static const char *const kConfig =
    "# network daemon configuration\n"
    "\n"
    "[server]\n"
    "host = 0.0.0.0        ; listen on every interface\n"
    "port = 8443\n"
    "backlog = 128\n"
    "verbose = Yes\n"
    "\n"
    "[logging]\n"
    "file = \"/var/log/miniad.log\"\n"
    "level = debug          # noisy while debugging\n"
    "rotate = on\n"
    "\n"
    "[workers]\n"
    "count = 8\n"
    "queue = 4096\n"
    "timeout_ms = 2500\n"
    "\n"
    "[limits]\n"
    "max_clients = 1024\n"
    "max_body = 1048576\n";

typedef struct Config {
  const char *host;
  long port;
  long backlog;
  int verbose;
  const char *logfile;
  const char *level;
  int rotate;
  long workers;
  long queue;
  long timeout_ms;
  long max_clients;
  long max_body;
} Config;

static const char *err_name(IniErr e) {
  switch (e) {
  case INI_OK:
    return "ok";
  case INI_ERR_MEMORY:
    return "memory";
  case INI_ERR_NO_SECTION:
    return "no-section";
  case INI_ERR_BAD_LINE:
    return "bad-line";
  case INI_ERR_BAD_VALUE:
    return "bad-value";
  case INI_ERR_DUP_KEY:
    return "dup-key";
  case INI_ERR_UNKNOWN_KEY:
    return "unknown-key";
  case INI_ERR_RANGE:
    break;
  }
  return "range";
}

/* Feed one configuration text to the lexer line by line, exactly like a
 * real loader would read a file it cannot mmap. */
static int parse_config(const char *text, IniStore *out) {
  char sec[64] = "";
  char line[256];
  int lineno = 0, errors = 0;
  const char *p = text;
  while (*p) {
    size_t n = 0;
    while (p[n] && p[n] != '\n' && n < sizeof line - 1)
      n++;
    memcpy(line, p, n);
    line[n] = '\0';
    p += n;
    if (*p == '\n')
      p++;
    lineno++;

    char s2[64], k2[64], v2[192];
    IniLineKind kind =
        ini_classify_line(line, s2, sizeof s2, k2, sizeof k2, v2, sizeof v2);
    switch (kind) {
    case INI_LINE_BLANK:
    case INI_LINE_COMMENT:
      break;
    case INI_LINE_SECTION:
      snprintf(sec, sizeof sec, "%s", s2);
      break;
    case INI_LINE_PAIR: {
      IniErr e;
      if (!sec[0]) {
        printf("error: key '%s' before any section (line %d)\n", k2, lineno);
        errors++;
        break;
      }
      e = ini_store_add(out, sec, k2, ini_unquote(v2), lineno);
      if (e != INI_OK) {
        printf("error: %s adding %s.%s (line %d)\n", err_name(e), sec, k2,
               lineno);
        errors++;
      }
      break;
    }
    case INI_LINE_BAD:
      printf("error: bad line '%s' (line %d)\n", line, lineno);
      errors++;
      break;
    }
  }
  return errors;
}

static void load_config(const IniStore *st, Config *cfg) {
  const char *s;
  long l;
  int f;
  if (ini_get_str(st, "server", "host", &s) == INI_OK)
    cfg->host = s;
  if (ini_get_int(st, "server", "port", 1, 65535, &l) == INI_OK)
    cfg->port = l;
  if (ini_get_int(st, "server", "backlog", 1, 4096, &l) == INI_OK)
    cfg->backlog = l;
  if (ini_get_flag(st, "server", "verbose", &f) == INI_OK)
    cfg->verbose = f;
  if (ini_get_str(st, "logging", "file", &s) == INI_OK)
    cfg->logfile = s;
  if (ini_get_str(st, "logging", "level", &s) == INI_OK)
    cfg->level = s;
  if (ini_get_flag(st, "logging", "rotate", &f) == INI_OK)
    cfg->rotate = f;
  if (ini_get_int(st, "workers", "count", 1, 256, &l) == INI_OK)
    cfg->workers = l;
  if (ini_get_int(st, "workers", "queue", 16, 65536, &l) == INI_OK)
    cfg->queue = l;
  if (ini_get_int(st, "workers", "timeout_ms", 10, 600000, &l) == INI_OK)
    cfg->timeout_ms = l;
  if (ini_get_int(st, "limits", "max_clients", 1, 1000000, &l) == INI_OK)
    cfg->max_clients = l;
  if (ini_get_int(st, "limits", "max_body", 1, 16777216, &l) == INI_OK)
    cfg->max_body = l;
}

/* Print every pair in declaration order; fold the text into a checksum so
 * a reviewer can diff the canonical form without reading it. */
static unsigned long long dump_canonical(const IniStore *st) {
  unsigned long long h = 1469598103934665603ULL;
  for (size_t i = 0; i < st->count; i++) {
    const IniPair *p = &st->pairs[i];
    printf("%s.%s = %s\n", p->section, p->key, p->value);
    h = ini_hash(p->section) ^ (h << 1) ^ (h >> 3);
    h = ini_hash(p->key) ^ (h << 1) ^ (h >> 3);
    h = ini_hash(p->value) ^ (h << 1) ^ (h >> 3);
  }
  return h;
}

int main(void) {
  IniStore st;
  Config cfg;
  const char *s;
  long l;
  int f;
  IniErr e1, e2, e3;
  unsigned long long h;
  int errors;

  ini_store_init(&st);
  errors = parse_config(kConfig, &st);
  printf("parsed %u pairs, %d errors\n", (unsigned)st.count, errors);

  memset(&cfg, 0, sizeof cfg);
  load_config(&st, &cfg);
  printf("host=%s port=%ld backlog=%ld verbose=%d\n", cfg.host, cfg.port,
         cfg.backlog, cfg.verbose);
  printf("log=%s level=%s rotate=%d\n", cfg.logfile, cfg.level, cfg.rotate);
  printf("workers=%ld queue=%ld timeout=%ldms\n", cfg.workers, cfg.queue,
         cfg.timeout_ms);
  printf("limits: clients=%ld body=%ld\n", cfg.max_clients, cfg.max_body);

  /* lookups that must fail, reported the way a daemon would */
  e1 = ini_get_int(&st, "server", "port2", 1, 65535, &l);
  e2 = ini_get_flag(&st, "logging", "level", &f);
  e3 = ini_get_int(&st, "limits", "max_body", 1, 8192, &l);
  printf("negative lookups: %s %s %s\n", err_name(e1), err_name(e2),
         err_name(e3));

  h = dump_canonical(&st);
  printf("checksum %08lx%08lx\n", (unsigned long)(h >> 32),
         (unsigned long)(h & 0xFFFFFFFFu));
  return errors == 0 && e1 == INI_ERR_UNKNOWN_KEY && e2 == INI_ERR_BAD_VALUE &&
                 e3 == INI_ERR_RANGE
             ? 0
             : 1;
}
