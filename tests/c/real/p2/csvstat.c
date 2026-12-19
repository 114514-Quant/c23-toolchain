/* csvstat.c - driver: per-column statistics over an embedded CSV table.
 *
 * Parses a fixed sensor-log table, converts numeric columns to long
 * long, prints per-column min/max/sum, then exercises the error paths
 * (unterminated quote, stray quote, bad integer) with line:col notes.
 */
#include <stdio.h>
#include <string.h>

#include "aux/csv.h"

// FEATURES: lang.prog.real-c11 lang.prog.multi-file lang.prog.data-structures lang.prog.numeric lang.std.c11-mode lang.decl.struct lang.decl.enum lang.expr.pointer-arith lang.stmt.switch lang.stmt.switch-fallthrough
// FEATURES-END

// CFLAGS: -std=c11
// FILES: aux/csv.c

static const char *const kLog[] = {
    "id,sensor,temp_c,humidity_pct,note",
    "1,thermo-a,21,44,\"room 1, door open\"",
    "2,thermo-a,22,47,",
    "3,thermo-b,19,52,\"garage\"",
    "4,thermo-b,23,51,\"say \"\"ok\"\" now\"",
    "5,thermo-a,25,49,\"room 2\"",
    NULL,
};

/* Sum of a column across data rows; skips rows where the field is not
 * a valid integer (returns count of parsed rows via *ok). */
static long long column_sum(const struct csv_field *rows, int nrows,
                            int col, int *ok) {
  long long sum = 0;
  int good = 0;
  for (int r = 0; r < nrows; r++) {
    long long v;
    if (csv_field_llong(&rows[r * CSV_MAX_FIELDS + col], &v) == 0) {
      sum += v;
      good++;
    }
  }
  *ok = good;
  return sum;
}

static void report_column(const struct csv_field *rows, int nrows,
                          const char *name, int col) {
  long long min = 0, max = 0, sum = 0;
  int started = 0, good = 0;

  for (int r = 0; r < nrows; r++) {
    long long v;
    if (csv_field_llong(&rows[r * CSV_MAX_FIELDS + col], &v) != 0)
      continue;
    if (!started) {
      min = max = v;
      started = 1;
    } else {
      if (v < min)
        min = v;
      if (v > max)
        max = v;
    }
    sum += v;
    good++;
  }
  if (!started) {
    printf("%-12s no numeric rows\n", name);
    return;
  }
  printf("%-12s n=%d min=%lld max=%lld sum=%lld\n", name, good, min, max,
         sum);
}

int main(void) {
  static struct csv_field rows[8][CSV_MAX_FIELDS];
  static char bufs[8][CSV_FIELD_MAX];
  struct csv_parser p;
  int nrows = 0;

  /* Phase 1: parse the table, echo fields of each row. */
  for (int li = 0; kLog[li] && nrows < 8; li++) {
    int nf = csv_parse_line(&p, kLog[li], bufs[nrows], CSV_FIELD_MAX,
                            rows[nrows]);
    if (nf < 0) {
      printf("row %d: parse error %d at col %d\n", li, nf,
             (int)p.err_col);
      continue;
    }
    printf("row %d: %d fields |", li, nf);
    for (int f = 0; f < nf; f++) {
      const struct csv_field *fl = &rows[nrows][f];
      printf(" %.*s", (int)fl->len, fl->begin);
    }
    printf("\n");
    nrows++;
  }

  /* Phase 2: numeric column statistics (columns 0, 2, 3). */
  report_column(&rows[1][0], nrows - 1, "id", 0);
  report_column(&rows[1][0], nrows - 1, "temp_c", 2);
  report_column(&rows[1][0], nrows - 1, "humidity_pct", 3);
  {
    int ok = 0;
    long long tsum = column_sum(&rows[1][0], nrows - 1, 2, &ok);
    printf("temp sum via helper=%lld (rows=%d)\n", tsum, ok);
  }

  /* Phase 3: error paths. */
  {
    struct csv_field f[CSV_MAX_FIELDS];
    char b[CSV_FIELD_MAX];
    int nf;

    nf = csv_parse_line(&p, "a,\"unterminated,b\n", b, CSV_FIELD_MAX, f);
    printf("unterminated: nf=%d err_col=%d state=%d\n", nf,
           (int)p.err_col, (int)p.state);

    nf = csv_parse_line(&p, "x\"y,z\n", b, CSV_FIELD_MAX, f);
    printf("stray quote: nf=%d err_col=%d state=%d\n", nf,
           (int)p.err_col, (int)p.state);

    nf = csv_parse_line(&p, "1,abc,-3\n", b, CSV_FIELD_MAX, f);
    long long v;
    int conv;
    printf("bad int: nf=%d conv=%d\n", nf, csv_field_llong(&f[1], &v));
    conv = csv_field_llong(&f[2], &v);
    printf("neg int: conv=%d val=%lld\n", conv == 0 ? 0 : -1, v);
    nf = csv_parse_line(&p, "9\n", b, CSV_FIELD_MAX, f);
    conv = csv_field_llong(&f[0], &v);
    printf("good int: conv=%d val=%lld\n", conv == 0 ? 0 : -1, v);

    /* Empty line and empty fields. */
    nf = csv_parse_line(&p, "\n", b, CSV_FIELD_MAX, f);
    printf("empty line: nf=%d\n", nf);
    nf = csv_parse_line(&p, ",,\n", b, CSV_FIELD_MAX, f);
    printf("empty fields: nf=%d lens=%d %d %d\n", nf, (int)f[0].len,
           (int)f[1].len, (int)f[2].len);
  }
  return 0;
}
