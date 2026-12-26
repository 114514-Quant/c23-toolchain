// p05_lineed.c -- a tiny line editor driven by a command script.
// p05_lineed.c: applies an edit script to an initially empty buffer.
// Commands are one per line: "a <text>" appends a line, "i N <text>"
// inserts before line N (1-based, clamped into [1, len+1]), "s N <text>"
// replaces line N, "d N" deletes line N, "c" clears the buffer and "p"
// prints it as "[k] text". Out-of-range targets are ignored. After the
// script runs, the final buffer is printed again together with the
// number of lines and total bytes.

// FEATURES: lang.prog.text lang.stmt.switch lang.decl.pointer-declarator
// MODE: run
// EXIT: 0
// ORACLE: any

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAXLINES 64

static char *buf[MAXLINES];
static int len;

static void cmd_append(const char *text) {
    if (len < MAXLINES) {
        buf[len] = malloc(strlen(text) + 1);
        strcpy(buf[len], text);
        len++;
    }
}

static void cmd_insert(int at, const char *text) {
    if (at < 1)
        at = 1;
    if (at > len + 1)
        at = len + 1;
    if (len >= MAXLINES)
        return;
    for (int i = len; i > at - 1; i--)
        buf[i] = buf[i - 1];
    buf[at - 1] = malloc(strlen(text) + 1);
    strcpy(buf[at - 1], text);
    len++;
}

static void cmd_delete(int at) {
    if (at < 1 || at > len)
        return;
    free(buf[at - 1]);
    for (int i = at - 1; i < len - 1; i++)
        buf[i] = buf[i + 1];
    len--;
}

static void cmd_set(int at, const char *text) {
    if (at < 1 || at > len)
        return;
    buf[at - 1] = realloc(buf[at - 1], strlen(text) + 1);
    strcpy(buf[at - 1], text);
}

/* Split a command line into the verb, the optional line number and the
 * rest of the line (trimmed). Returns the verb character or 0. */
static char split_cmd(char *line, int *num, char **text) {
    char *p = line;
    while (*p == ' ' || *p == '\t')
        p++;
    if (*p == 0)
        return 0;
    char verb = *p++;
    while (*p == ' ' || *p == '\t')
        p++;
    *num = 0;
    *text = NULL;
    if (*p >= '0' && *p <= '9') {
        while (*p >= '0' && *p <= '9')
            *num = *num * 10 + (*p++ - '0');
        while (*p == ' ')
            p++;
    }
    if (*p) {
        *text = p;
        char *q = p + strlen(p);
        while (q > p && (q[-1] == ' ' || q[-1] == '\t'))
            q--;
        *q = 0;
    }
    return verb;
}

/* Apply one script line to the buffer. Returns 0 on success. */
static int apply_cmd(char *line) {
    char *text;
    int num;
    char verb = split_cmd(line, &num, &text);
    switch (verb) {
    case 'a':
        cmd_append(text ? text : "");
        return 0;
    case 'i':
        cmd_insert(num, text ? text : "");
        return 0;
    case 's':
        cmd_set(num, text ? text : "");
        return 0;
    case 'd':
        cmd_delete(num);
        return 0;
    case 'c':
        len = 0;
        return 0;
    case 'p':
        for (int i = 0; i < len; i++)
            printf("[%d] %s\n", i + 1, buf[i]);
        return 0;
    default:
        return -1;
    }
}

static const char *script =
    "a alpha\n"
    "a bravo\n"
    "i 2 inserted-charlie\n"
    "i 99 appended-delta\n"
    "s 1 ALPHA\n"
    "d 3\n"
    "p\n"
    "a echo\n"
    "c\n"
    "a final\n"
    "p\n";

int main(void) {
    /* Walk the script line by line without modifying it. */
    const char *p = script;
    while (*p) {
        const char *nl = strchr(p, '\n');
        char work[128];
        size_t n = nl ? (size_t)(nl - p) : strlen(p);
        memcpy(work, p, n);
        work[n] = 0;
        if (apply_cmd(work) != 0) {
            printf("bad command\n");
            return 1;
        }
        if (!nl)
            break;
        p = nl + 1;
    }
    int bytes = 0;
    for (int i = 0; i < len; i++)
        bytes += (int)strlen(buf[i]);
    printf("== %d lines, %d bytes ==\n", len, bytes);
    for (int i = 0; i < len; i++)
        printf("[%d] %s\n", i + 1, buf[i]);
    return 0;
}
