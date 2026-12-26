// p06_wrap.c -- greedy word wrap (fmt(1)-style reflow).
// p06_wrap.c: reflows the embedded paragraphs to the width given on the
// command line. Words longer than the width are never split; a blank
// input line starts a new paragraph and is echoed as an empty line.
// After the wrapped text the program prints how many output lines it
// produced and the length of the longest one.

// FEATURES: lang.prog.text lang.func.main-args lang.expr.logical
// MODE: run
// EXIT: 0
// ARGS: 16
// ORACLE: any

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char text[] =
    "the little engine puffed and chugged over the sleepy hills "
    "while the moon kept a careful eye on every turning wheel\n"
    "\n"
    "down in the valley the baker kneaded dough before sunrise "
    "and the smell of warm bread woke the whole street\n"
    "\n"
    "no word of this paragraph is longer than the width so it "
    "reflows into several tidy lines";

int main(int argc, char **argv) {
    if (argc != 2) {
        printf("usage: p06_wrap WIDTH\n");
        return 1;
    }
    int width = atoi(argv[1]);
    if (width < 4)
        width = 4;
    int out_lines = 0;
    int longest = 0;
    const char *p = text;
    while (*p) {
        /* one paragraph per iteration: up to the next blank line */
        const char *end = strstr(p, "\n\n");
        size_t plen = end ? (size_t)(end - p) : strlen(p);
        char para[512];
        memcpy(para, p, plen);
        para[plen] = 0;
        /* emit words greedily */
        int cur = 0;
        int started = 0;
        const char *q = para;
        while (*q) {
            while (*q == ' ')
                q++;
            if (!*q)
                break;
            const char *w = q;
            while (*q && *q != ' ')
                q++;
            size_t wlen = (size_t)(q - w);
            if (started && cur + 1 + (int)wlen > width) {
                printf("\n");
                out_lines++;
                started = 0;
                cur = 0;
            }
            if (!started) {
                started = 1;
                cur = 0;
            } else {
                putchar(' ');
                cur++;
            }
            for (size_t i = 0; i < wlen; i++)
                putchar(w[i]);
            cur += (int)wlen;
            if (cur > longest)
                longest = cur;
        }
        if (started) {
            printf("\n");
            out_lines++;
        }
        if (!end)
            break;
        p = end + 2;
        printf("\n");
        out_lines++;
    }
    printf("lines %d longest %d\n", out_lines, longest);
    return 0;
}
