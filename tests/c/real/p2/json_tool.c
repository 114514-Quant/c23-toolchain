/* json_tool.c - driver: parse, query, print, summarise.
 *
 * Exercises the parser with one realistic document, a few path queries,
 * one broken document (error path with offset), and the two printers.
 */
// FEATURES: lang.prog.real-c11 lang.prog.multi-file lang.prog.interpreter lang.prog.data-structures lang.std.c11-mode lang.decl.union lang.stmt.switch lang.func.recursion lang.init.designated
// CFLAGS: -std=c11
// ORACLE: gcc
// FILES: aux/json_parse.c aux/json_query.c
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aux/json_tool.h"

static const char *const kDoc =
    "{\n"
    "  \"service\": \"metrics-ingest\",\n"
    "  \"version\": 7,\n"
    "  \"debug\": true,\n"
    "  \"endpoints\": [\n"
    "    {\"path\": \"/v1/put\", \"timeout\": 30, \"retries\": 3},\n"
    "    {\"path\": \"/v1/scan\", \"timeout\": 120, \"retries\": 0}\n"
    "  ],\n"
    "  \"limits\": {\"rate\": 6000, \"burst\": 250, \"max_body\": 65536},\n"
    "  \"tags\": [\"edge\", \"eu-west\", \"prod\"],\n"
    "  \"owner\": null\n"
    "}\n";

static const char *const kBroken =
    "{\"a\": 1, \"list\": [2, 3, \"x\"], \"tail\":}";

static void show(const JsonVal *root, const char *path) {
  JsonVal *v = json_path(root, path);
  printf("path %-18s -> ", path);
  if (!v) {
    printf("%s", "<missing>\n");
    return;
  }
  switch (v->kind) {
  case JSON_NULL:
    printf("%s", "null\n");
    break;
  case JSON_BOOL:
    printf("bool %s\n", v->u.flag ? "true" : "false");
    break;
  case JSON_INT:
    printf("int %ld\n", v->u.integer);
    break;
  case JSON_STRING:
    printf("string \"%s\"\n", v->u.text);
    break;
  default:
    printf("container (%s)\n", v->kind == JSON_ARRAY ? "array" : "object");
    break;
  }
}

int main(void) {
  const char *err;
  int errpos;
  JsonVal *root = json_parse(kDoc, &err, &errpos);
  JsonStats st;

  if (!root) {
    printf("parse failed: %s at %d\n", err, errpos);
    return 1;
  }
  printf("parsed ok\n");

  json_print_compact(root);
  json_print_pretty(root);

  show(root, "service");
  show(root, "version");
  show(root, "debug");
  show(root, "owner");
  show(root, "endpoints.0.path");
  show(root, "endpoints.1.timeout");
  show(root, "limits.rate");
  show(root, "tags.2");
  show(root, "tags.3");
  show(root, "nope.deep");

  json_stats(root, &st);
  printf("stats: nodes=%u objects=%u arrays=%u strings=%u ints=%u "
         "flags=%u nulls=%u depth=%u width=%u\n",
         (unsigned)st.nodes, (unsigned)st.objects, (unsigned)st.arrays,
         (unsigned)st.strings, (unsigned)st.ints, (unsigned)st.flags,
         (unsigned)st.nulls, (unsigned)st.max_depth, (unsigned)st.max_width);

  {
    JsonVal *eps = json_path(root, "endpoints");
    size_t i;
    long total_timeout = 0;
    for (i = 0; i < eps->u.arr.count; i++) {
      JsonVal *e = eps->u.arr.items[i];
      JsonVal *t = json_path(e, "timeout");
      JsonVal *r = json_path(e, "retries");
      total_timeout += t->u.integer;
      printf("ep %u: %s timeout=%ld retries=%ld\n", (unsigned)i,
             json_path(e, "path")->u.text, t->u.integer, r->u.integer);
    }
    printf("total timeout %ld\n", total_timeout);
  }

  {
    JsonVal *bad = json_parse(kBroken, &err, &errpos);
    printf("broken doc: %s at %d\n", bad ? "accepted?!" : err, errpos);
    json_free(bad);
  }

  json_free(root);
  return 0;
}
