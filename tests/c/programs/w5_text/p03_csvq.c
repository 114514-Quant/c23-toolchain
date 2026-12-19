// p03_csvq.c -- quoted-field CSV parser and re-emitter.
// p03_csvq.c: parses a small CSV table in which fields may be quoted,
// contain commas and escaped double quotes ("" inside a quoted field),
// then re-emits every row in a canonical "a | b | c" form and prints a
// summary of the table shape. A field is quoted iff it starts with a
// double quote; inside quotes a doubled quote is a literal quote and a
// comma is data, not a separator.

// FEATURES: lang.prog.text lang.decl.struct lang.stmt.break-continue
// MODE: run
// EXIT: 0
// ORACLE: any

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXF 8
#define FLEN 32

typedef struct {
    char f[MAXF][FLEN];
    int n;
} Row;

/* Parse one CSV line into row. Returns 0 on success, -1 on a malformed
 * line (unterminated quote or a field that does not fit). */
static int parse_row(const char *s, Row *row) {
    row->n = 0;
    const char *p = s;
    while (*p && *p != '\n') {
        if (row->n >= MAXF)
            return -1;
        char *dst = row->f[row->n];
        int len = 0;
        if (*p == '"') {
            p++;
            for (;;) {
                if (*p == '"') {
                    if (p[1] == '"') {
                        if (len + 1 >= FLEN) return -1;
                        dst[len++] = '"';
                        p += 2;
                    } else {
                        p++;
                        break;
                    }
                } else if (*p == 0 || *p == '\n') {
                    return -1; /* unterminated quote */
                } else {
                    if (len + 1 >= FLEN) return -1;
                    dst[len++] = *p++;
                }
            }
            if (*p != 0 && *p != '\n' && *p != ',')
                return -1; /* junk after closing quote */
        } else {
            while (*p && *p != '\n' && *p != ',') {
                if (len + 1 >= FLEN)
                    return -1;
                dst[len++] = *p++;
            }
        }
        dst[len] = 0;
        row->n++;
        if (*p == ',')
            p++;
        else
            break;
    }
    return row->n > 0 ? 0 : -1;
}

static const char *table =
    "item,qty,note\n"
    "widget,3,\"plain, simple\"\n"
    "gadget,1,\"says \"\"xl\"\"\"\n"
    "nut,12,bulk\n"
    "bolt,7,\"\"\n";

int main(void) {
    const char *lines[8];
    int nlines = 0;
    const char *p = table;
    while (*p) {
        lines[nlines++] = p;
        const char *nl = strchr(p, '\n');
        if (!nl)
            break;
        p = nl + 1;
    }
    Row rows[8];
    for (int i = 0; i < nlines; i++) {
        if (parse_row(lines[i], &rows[i]) != 0) {
            printf("ERR row %d\n", i + 1);
            return 1;
        }
    }
    int cols = rows[0].n;
    int cells = 0;
    for (int i = 0; i < nlines; i++) {
        if (rows[i].n != cols) {
            printf("ERR row %d has %d of %d fields\n", i + 1, rows[i].n, cols);
            return 1;
        }
        printf("row %d:", i + 1);
        for (int j = 0; j < rows[i].n; j++)
            printf(" [%s]", rows[i].f[j]);
        printf("\n");
        cells += rows[i].n;
    }
    printf("rows %d cols %d cells %d\n", nlines, cols, cells);
    return 0;
}
