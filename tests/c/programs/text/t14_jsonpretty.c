// FEATURES: lang.prog.interpreter lang.prog.text lang.func.recursion
// MODE: run
// EXIT: 0
// STDIN: t14_jsonpretty.in
// ORACLE: none
/* JSON pretty-printer: parses one JSON document from stdin (RFC 8259 subset:
   objects, arrays, strings with escapes, numbers, kept as raw text, true,
   false, null). Numbers and string bodies are re-emitted verbatim (no
   numeric conversion). A malformed document prints "ERR" and exits 1. */
#include <stdio.h>

static const char *src;
static int err;

static void skip_ws(void) {
    while (*src == ' ' || *src == '\t' || *src == '\n' || *src == '\r') src++;
}

static void value(int depth);
static void member(int depth);
static void element(int depth);

static void emit(int depth, const char *s) {
    int i;
    for (i = 0; i < depth; i++) { putchar(' '); putchar(' '); }
    while (*s) putchar(*s++);
}

static void string_lit(void) {
    /* src points at the opening quote; re-emit the body verbatim */
    putchar('"');
    src++;
    while (*src && *src != '"') {
        if (*src == '\\') {
            putchar(*src++);
            if (*src) putchar(*src++);
        } else {
            if ((unsigned char)*src < 0x20) { err = 1; return; }
            putchar(*src++);
        }
    }
    if (*src != '"') { err = 1; return; }
    putchar('"');
    src++;
}

static void value(int depth) {
    skip_ws();
    if (*src == '"') {
        string_lit();
    } else if (*src == '{') {
        src++;
        skip_ws();
        if (*src == '}') {
            src++;
            printf("{}");
        } else {
            printf("{\n");
            member(depth + 1);
        }
    } else if (*src == '[') {
        src++;
        skip_ws();
        if (*src == ']') {
            src++;
            printf("[]");
        } else {
            printf("[\n");
            element(depth + 1);
        }
    } else if (*src == 't') {
        if (src[1] == 'r' && src[2] == 'u' && src[3] == 'e') { printf("true"); src += 4; }
        else err = 1;
    } else if (*src == 'f') {
        if (src[1] == 'a' && src[2] == 'l' && src[3] == 's' && src[4] == 'e') { printf("false"); src += 5; }
        else err = 1;
    } else if (*src == 'n') {
        if (src[1] == 'u' && src[2] == 'l' && src[3] == 'l') { printf("null"); src += 4; }
        else err = 1;
    } else if (*src == '-' || (*src >= '0' && *src <= '9')) {
        while ((*src >= '0' && *src <= '9') || *src == '-' || *src == '+' ||
               *src == '.' || *src == 'e' || *src == 'E')
            putchar(*src++);
    } else {
        err = 1;
    }
}

static void member(int depth) {
    emit(depth, "");
    string_lit();
    skip_ws();
    if (*src != ':') { err = 1; return; }
    src++;
    putchar(':');
    putchar(' ');
    value(depth);
    if (err) return;
    skip_ws();
    if (*src == ',') {
        src++;
        putchar(',');
        putchar('\n');
        member(depth);
    } else if (*src == '}') {
        putchar('\n');
        emit(depth - 1, "}");
        src++;
    } else {
        err = 1;
    }
}

static void element(int depth) {
    emit(depth, "");
    value(depth);
    if (err) return;
    skip_ws();
    if (*src == ',') {
        src++;
        putchar(',');
        putchar('\n');
        element(depth);
    } else if (*src == ']') {
        putchar('\n');
        emit(depth - 1, "]");
        src++;
    } else {
        err = 1;
    }
}

int main(void) {
    static char buf[65536];
    size_t n = 0;
    int c;
    while ((c = getchar()) != EOF)
        if (n + 1 < sizeof buf) buf[n++] = (char)c;
    buf[n] = '\0';
    src = buf;
    value(0);
    skip_ws();
    if (err || *src) {
        printf("\nERR\n");
        return 1;
    }
    printf("\n");
    return 0;
}
