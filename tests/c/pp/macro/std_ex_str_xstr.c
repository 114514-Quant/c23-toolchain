// FEATURES: pp.std-examples pp.stringize pp.paste
// MODE: pp
// C23 6.10.4.5 EXAMPLE 4 (without the computed #include line, which is
// covered by std_ex_incfile.c): creating character string literals and
// concatenating tokens.
#define str(s) # s
#define xstr(s) str(s)
#define debug(s, t) printf("x" # s "= %d, x" # t "= %s", \
                           x ## s, x ## t)
#define glue(a, b) a ## b
#define xglue(a, b) glue(a, b)
#define HIGHLOW "hello"
#define LOW LOW ", world"
debug(1, 2);
fputs(str(strncmp("abc\0d", "abc", '\4') // this goes away
      == 0) str(: @\n), s);
glue(HIGH, LOW);
xglue(HIGH, LOW)
