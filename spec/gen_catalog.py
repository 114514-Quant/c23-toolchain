#!/usr/bin/env python3
"""Generator of spec/catalog/{lang,pp,libc}.json — LOCKED (Leader-owned). Feature ids are referenced
by test metadata (`// FEATURES:`) and by scripts/coverage.py."""
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent

LANG = {
 "lex": [("keywords", "6.4.1", "all C23 keywords and alternate spellings"), ("identifiers", "6.4.2", "identifiers incl. UCNs / UTF-8"),
         ("int-dec", "6.4.4.1", "decimal integer constants"), ("int-oct", "6.4.4.1", "octal"), ("int-hex", "6.4.4.1", "hexadecimal"),
         ("int-bin", "6.4.4.1", "binary 0b constants (C23)"), ("int-suffix", "6.4.4.1", "u/l/ll suffixes"),
         ("int-type", "6.4.4.1", "type of an integer constant (table)"), ("digit-sep", "6.4.4.1", "digit separators ' (C23)"),
         ("bitint-suffix", "6.4.4.1", "wb/uwb suffixes (C23)"), ("float-dec", "6.4.4.2", "decimal floating constants"),
         ("float-hex", "6.4.4.2", "hexadecimal floating constants"), ("float-suffix", "6.4.4.2", "f/l suffixes"),
         ("char-const", "6.4.4.5", "character constants"), ("char-escapes", "6.4.4.5", "escape sequences (simple/octal/hex/UCN)"),
         ("char-prefix", "6.4.4.5", "u8/u/U/L character constants"), ("string-lit", "6.4.5", "string literals"),
         ("string-concat", "6.4.5", "adjacent string literal concatenation"), ("string-prefix", "6.4.5", "u8/u/U/L string literals"),
         ("comments", "6.4.9", "comments"), ("digraphs", "6.4.6", "digraphs"), ("line-splice", "5.1.1.2", "backslash-newline"),
         ("predef-constants", "6.4.4.6", "true/false/nullptr (C23)")],
 "type": [("int-sizes", "6.2.5", "sizes/ranges of integer types (LP64)"), ("char-signed", "6.2.5", "plain char is signed"),
          ("bool", "6.2.5", "bool type and conversion to bool"), ("promotion", "6.3.1.1", "integer promotions"),
          ("uac", "6.3.1.8", "usual arithmetic conversions"), ("int-conv", "6.3.1.3", "integer conversions"),
          ("float-conv", "6.3.1.4", "real floating ↔ integer conversions"), ("unsigned-wrap", "6.2.5", "unsigned modular arithmetic"),
          ("float-arith", "6.5", "float arithmetic"), ("double-arith", "6.5", "double arithmetic"), ("long-double", "6.2.5", "long double (x87 80-bit)"),
          ("nan-inf", "F", "NaN/infinity behaviour in comparisons/arithmetic"), ("bitint", "6.2.5", "_BitInt(N) types (C23)"),
          ("enum-underlying", "6.7.3.3", "enum underlying type"), ("enum-fixed", "6.7.3.3", "enum with fixed underlying type (C23)"),
          ("pointer-conv", "6.3.2.3", "pointer conversions"), ("void-ptr", "6.3.2.3", "void* conversions"),
          ("nullptr-t", "6.3.2.4", "nullptr_t (C23)"), ("compat", "6.2.7", "compatible and composite types"),
          ("qualifiers", "6.7.4", "const/volatile/restrict")],
 "decl": [("storage-static", "6.7.2", "static storage"), ("storage-extern", "6.7.2", "extern declarations"),
          ("linkage-multi-tu", "6.2.2", "linkage across translation units"), ("tentative", "6.9.3", "tentative definitions"),
          ("static-local", "6.7.2", "block-scope static objects"), ("thread-local", "6.7.2", "thread_local objects"),
          ("typedef", "6.7.9", "typedef names"), ("pointer-declarator", "6.7.7.2", "pointer declarators"),
          ("array-declarator", "6.7.7.3", "array declarators"), ("function-declarator", "6.7.7.4", "function declarators/prototypes"),
          ("complex-declarator", "6.7.7", "nested declarators"), ("abstract-declarator", "6.7.8", "type names"),
          ("func-ptr", "6.7.7", "pointers to functions"), ("vla", "6.7.7.3", "variable length arrays"),
          ("array-param-static", "6.7.7.4", "[static n] parameters"), ("struct", "6.7.3.2", "structures"), ("union", "6.7.3.2", "unions"),
          ("anon-member", "6.7.3.2", "anonymous structures/unions"), ("bitfield", "6.7.3.2", "bit-fields"),
          ("flex-array", "6.7.3.2", "flexible array members"), ("enum", "6.7.3.3", "enumerations"), ("tag-scope", "6.7.3.4", "tag scopes"),
          ("tag-redecl-c23", "6.7.3.4", "compatible tag redefinition (C23)"), ("alignas", "6.7.6", "alignas"), ("alignof", "6.5.4.5", "alignof"),
          ("static-assert", "6.7.12", "static_assert"), ("static-assert-nomsg", "6.7.12", "static_assert without message (C23)"),
          ("constexpr", "6.7.2", "constexpr objects (C23)"), ("auto", "6.7.10", "auto type inference (C23)"), ("typeof", "6.7.3.6", "typeof (C23)"),
          ("typeof-unqual", "6.7.3.6", "typeof_unqual (C23)"), ("attributes", "6.7.13", "attribute syntax (C23)"),
          ("attr-std", "6.7.13", "standard attributes deprecated/fallthrough/maybe_unused/nodiscard/noreturn/unsequenced/reproducible"),
          ("inline", "6.7.5", "inline functions"), ("noreturn", "6.7.5", "_Noreturn / [[noreturn]]"),
          ("unnamed-params", "6.9.2", "unnamed parameters in definitions (C23)"), ("empty-parens", "6.7.7.4", "f() means f(void) (C23)")],
 "init": [("scalar", "6.7.11", "scalar initializers"), ("array", "6.7.11", "array initializers"), ("struct", "6.7.11", "struct initializers"),
          ("union", "6.7.11", "union initializers"), ("designated", "6.7.11", "designated initializers"),
          ("brace-elision", "6.7.11", "brace elision / nested"), ("string-array", "6.7.11", "char arrays from string literals"),
          ("unknown-size", "6.7.11", "array size from initializer"), ("zero-fill", "6.7.11", "implicit zero initialisation"),
          ("empty-braces", "6.7.11", "empty initializer {} (C23)"), ("static-address", "6.6", "address constants in static initializers"),
          ("compound-literal", "6.5.3.6", "compound literals"), ("compound-literal-storage", "6.5.3.6", "storage-class compound literals (C23)")],
 "expr": [("arith", "6.5.6", "additive/multiplicative operators"), ("div-mod", "6.5.6", "division truncates toward zero"),
          ("shift", "6.5.8", "shift operators"), ("bitwise", "6.5.11", "bitwise operators"), ("relational", "6.5.9", "relational operators"),
          ("equality", "6.5.10", "equality operators"), ("logical", "6.5.14", "&& || short-circuit"), ("conditional", "6.5.16", "?: operator"),
          ("cond-pointer-types", "6.5.16", "?: with pointers / null pointer constants"), ("assign", "6.5.17.2", "simple assignment"),
          ("compound-assign", "6.5.17.3", "compound assignment"), ("incdec", "6.5.3.5", "++ and --"), ("comma", "6.5.18", "comma operator"),
          ("cast", "6.5.5", "cast operator"), ("sizeof", "6.5.4.5", "sizeof"), ("sizeof-vla", "6.5.4.5", "sizeof of VLA"),
          ("generic", "6.5.2.1", "_Generic selection"), ("pointer-arith", "6.5.7", "pointer arithmetic / ptrdiff"),
          ("pointer-compare", "6.5.9", "pointer comparisons"), ("subscript", "6.5.3.2", "array subscripting"),
          ("member", "6.5.3.4", ". and -> member access"), ("call", "6.5.3.3", "function calls"), ("addr-deref", "6.5.4.3", "& and *"),
          ("string-literal-obj", "6.4.5", "string literal objects"), ("const-expr", "6.6", "integer constant expressions"),
          ("offsetof", "7.21", "offsetof")],
 "stmt": [("if", "6.8.5.2", "if/else"), ("switch", "6.8.5.3", "switch"), ("switch-fallthrough", "6.8.5.3", "case fallthrough/default placement"),
          ("while", "6.8.6.2", "while"), ("do", "6.8.6.3", "do-while"), ("for", "6.8.6.4", "for"), ("for-decl", "6.8.6.4", "for with declaration"),
          ("break-continue", "6.8.7", "break/continue"), ("goto", "6.8.7.2", "goto"), ("labels-c23", "6.8.2", "labels before declarations / at block end (C23)"),
          ("return", "6.8.7.5", "return"), ("compound-scope", "6.8.3", "block scopes and shadowing"), ("null", "6.8.4", "null statement")],
 "func": [("definition", "6.9.2", "function definitions"), ("recursion", "6.9.2", "recursion"), ("prototype-conv", "6.5.3.3", "argument conversion via prototype"),
          ("many-args", "ABI", "more than 6 integer args (stack)"), ("float-args", "ABI", "float/double arguments and returns"),
          ("struct-arg", "ABI", "structs passed by value"), ("struct-ret", "ABI", "small structs returned in registers"),
          ("struct-ret-large", "ABI", "large structs returned via hidden pointer"), ("varargs", "7.16", "variadic functions"),
          ("va-copy", "7.16", "va_copy / passing va_list"), ("func-pointer-call", "6.5.3.3", "calls through function pointers"),
          ("main-args", "5.1.2.3.2", "argc/argv"), ("main-implicit-return", "5.1.2.3.4", "falling off main returns 0")],
 "diag": [("syntax", "6", "syntax errors"), ("undeclared", "6.5.2", "undeclared identifiers"), ("type-mismatch", "6.5", "operand type constraints"),
          ("constraint-assign", "6.5.17.2", "assignment constraints"), ("lvalue", "6.5.17", "non-lvalue assignment"), ("redecl", "6.7", "conflicting redeclarations"),
          ("static-assert", "6.7.12", "failing static_assert"), ("constexpr", "6.7.2", "constexpr constraints"), ("goto-label", "6.8.7.2", "undefined labels"),
          ("break-outside", "6.8.7", "break/continue outside loop"), ("case-dup", "6.8.5.3", "duplicate case values"),
          ("incomplete-type", "6.7.3.2", "incomplete object types"), ("qualifier", "6.5.17.2", "discarding const"), ("call-args", "6.5.3.3", "wrong argument count")],
 "prog": [("sort", "-", "sorting/searching programs"), ("data-structures", "-", "lists/trees/hash tables"), ("text", "-", "text processing"),
          ("numeric", "-", "numeric algorithms / bignum"), ("interpreter", "-", "small interpreters/parsers"), ("multi-file", "-", "multi-TU programs"),
          ("smoke", "-", "walking-skeleton smoke programs")],
}

PP = [("obj-macro", "6.10.5", "object-like macros"), ("func-macro", "6.10.5", "function-like macros"), ("stringize", "6.10.5.2", "# operator"),
      ("paste", "6.10.5.3", "## operator"), ("rescan", "6.10.5.4", "rescanning and hide sets"), ("va-args", "6.10.5", "__VA_ARGS__"),
      ("va-opt", "6.10.5.2", "__VA_OPT__ (C23)"), ("std-examples", "6.10.5.6", "standard's macro examples"), ("undef", "6.10.5.5", "#undef"),
      ("redefine", "6.10.5", "benign redefinition"), ("if", "6.10.2", "#if"), ("ifdef", "6.10.2", "#ifdef/#ifndef"), ("elif", "6.10.2", "#elif"),
      ("elifdef", "6.10.2", "#elifdef/#elifndef (C23)"), ("nesting", "6.10.2", "nested conditionals / skipped groups"), ("defined", "6.10.2", "defined operator"),
      ("if-arith", "6.10.2", "intmax_t arithmetic in #if"), ("if-unsigned", "6.10.2", "uintmax_t in #if"), ("if-char-const", "6.10.2", "character constants in #if"),
      ("has-include", "6.10.2", "__has_include (C23)"), ("has-c-attribute", "6.10.2", "__has_c_attribute (C23)"), ("has-embed", "6.10.2", "__has_embed (C23)"),
      ("include-quote", "6.10.3", "#include \"...\""), ("include-angle", "6.10.3", "#include <...>"), ("include-macro", "6.10.3", "computed #include"),
      ("include-guard", "6.10.3", "include guards"), ("pragma-once", "-", "#pragma once"), ("line", "6.10.6", "#line"), ("error", "6.10.7", "#error"),
      ("warning", "6.10.7", "#warning (C23)"), ("pragma", "6.10.8", "#pragma"), ("pragma-op", "6.10.11", "_Pragma operator"),
      ("null-directive", "6.10.9", "null directive"), ("predef-std", "6.10.10", "__STDC__ / __STDC_VERSION__ etc."),
      ("predef-file-line", "6.10.10", "__FILE__/__LINE__"), ("predef-date-time", "6.10.10", "__DATE__/__TIME__"), ("embed", "6.10.4", "#embed (C23)"),
      ("embed-params", "6.10.4", "#embed limit/prefix/suffix/if_empty"), ("digraph-hash", "6.4.6", "%: directives"), ("empty-args", "6.10.5", "empty macro arguments"),
      ("nested-calls", "6.10.5", "nested macro invocations / args spanning lines")]

def fns(*names): return [(n, "function") for n in names]
def macs(*names): return [(n, "macro") for n in names]
def tys(*names): return [(n, "type") for n in names]
def fl(*names):
    out = []
    for n in names:
        out += [(n, "function"), (n + "f", "function"), (n + "l", "function")]
    return out

LIBC = {
 "assert.h": macs("assert"),
 "ctype.h": fns("isalnum", "isalpha", "isblank", "iscntrl", "isdigit", "isgraph", "islower", "isprint", "ispunct", "isspace", "isupper", "isxdigit", "tolower", "toupper"),
 "errno.h": macs("errno", "EDOM", "EILSEQ", "ERANGE"),
 "fenv.h": tys("fenv_t", "fexcept_t", "femode_t") + fns("feclearexcept", "fegetexceptflag", "feraiseexcept", "fesetexcept", "fesetexceptflag", "fetestexceptflag",
           "fetestexcept", "fegetmode", "fegetround", "fesetmode", "fesetround", "fegetenv", "feholdexcept", "fesetenv", "feupdateenv") +
           macs("FE_DIVBYZERO", "FE_INEXACT", "FE_INVALID", "FE_OVERFLOW", "FE_UNDERFLOW", "FE_ALL_EXCEPT", "FE_DOWNWARD", "FE_TONEAREST", "FE_TOWARDZERO", "FE_UPWARD", "FE_DFL_ENV", "FE_DFL_MODE"),
 "float.h": macs("FLT_RADIX", "FLT_MANT_DIG", "DBL_MANT_DIG", "LDBL_MANT_DIG", "FLT_DECIMAL_DIG", "DBL_DECIMAL_DIG", "LDBL_DECIMAL_DIG", "DECIMAL_DIG",
           "FLT_DIG", "DBL_DIG", "LDBL_DIG", "FLT_MIN_EXP", "DBL_MIN_EXP", "LDBL_MIN_EXP", "FLT_MIN_10_EXP", "DBL_MIN_10_EXP", "LDBL_MIN_10_EXP",
           "FLT_MAX_EXP", "DBL_MAX_EXP", "LDBL_MAX_EXP", "FLT_MAX_10_EXP", "DBL_MAX_10_EXP", "LDBL_MAX_10_EXP", "FLT_MAX", "DBL_MAX", "LDBL_MAX",
           "FLT_NORM_MAX", "DBL_NORM_MAX", "LDBL_NORM_MAX", "FLT_EPSILON", "DBL_EPSILON", "LDBL_EPSILON", "FLT_MIN", "DBL_MIN", "LDBL_MIN",
           "FLT_TRUE_MIN", "DBL_TRUE_MIN", "LDBL_TRUE_MIN", "FLT_EVAL_METHOD", "FLT_ROUNDS", "FLT_IS_IEC_60559", "DBL_IS_IEC_60559", "LDBL_IS_IEC_60559",
           "INFINITY", "NAN", "FLT_SNAN", "DBL_SNAN", "LDBL_SNAN"),
 "inttypes.h": tys("imaxdiv_t") + fns("imaxabs", "imaxdiv", "strtoimax", "strtoumax", "wcstoimax", "wcstoumax") +
           macs(*[p + c + n for p in ("PRI", "SCN") for c in "dioux" + ("X" if False else "") for n in ("8", "16", "32", "64", "MAX", "PTR", "LEAST8", "FAST32")] , "PRIX64", "PRIb32", "PRIB32", "SCNb32"),
 "iso646.h": macs("and", "and_eq", "bitand", "bitor", "compl", "not", "not_eq", "or", "or_eq", "xor", "xor_eq"),
 "limits.h": macs("CHAR_BIT", "BOOL_WIDTH", "CHAR_WIDTH", "SCHAR_WIDTH", "UCHAR_WIDTH", "SHRT_WIDTH", "USHRT_WIDTH", "INT_WIDTH", "UINT_WIDTH",
           "LONG_WIDTH", "ULONG_WIDTH", "LLONG_WIDTH", "ULLONG_WIDTH", "BITINT_MAXWIDTH", "MB_LEN_MAX", "SCHAR_MIN", "SCHAR_MAX", "UCHAR_MAX",
           "CHAR_MIN", "CHAR_MAX", "SHRT_MIN", "SHRT_MAX", "USHRT_MAX", "INT_MIN", "INT_MAX", "UINT_MAX", "LONG_MIN", "LONG_MAX", "ULONG_MAX",
           "LLONG_MIN", "LLONG_MAX", "ULLONG_MAX"),
 "locale.h": tys("struct lconv") + fns("setlocale", "localeconv") + macs("LC_ALL", "LC_COLLATE", "LC_CTYPE", "LC_MONETARY", "LC_NUMERIC", "LC_TIME"),
 "math.h": tys("float_t", "double_t") +
           macs("FP_INFINITE", "FP_NAN", "FP_NORMAL", "FP_SUBNORMAL", "FP_ZERO", "HUGE_VAL", "HUGE_VALF", "HUGE_VALL", "INFINITY", "NAN",
                "FP_ILOGB0", "FP_ILOGBNAN", "MATH_ERRNO", "MATH_ERREXCEPT", "math_errhandling",
                "fpclassify", "iscanonical", "isfinite", "isinf", "isnan", "isnormal", "signbit", "issignaling", "issubnormal", "iszero",
                "isgreater", "isgreaterequal", "isless", "islessequal", "islessgreater", "isunordered", "iseqsig") +
           fl("acos", "asin", "atan", "atan2", "cos", "sin", "tan", "acospi", "asinpi", "atanpi", "atan2pi", "cospi", "sinpi", "tanpi",
              "acosh", "asinh", "atanh", "cosh", "sinh", "tanh", "exp", "exp10", "exp10m1", "exp2", "exp2m1", "expm1", "frexp", "ilogb", "ldexp",
              "llogb", "log", "log10", "log10p1", "log1p", "logp1", "log2", "log2p1", "logb", "modf", "scalbn", "scalbln", "cbrt", "compoundn",
              "fabs", "hypot", "pow", "pown", "powr", "rootn", "rsqrt", "sqrt", "erf", "erfc", "lgamma", "tgamma", "ceil", "floor", "nearbyint",
              "rint", "lrint", "llrint", "round", "lround", "llround", "roundeven", "trunc", "fromfp", "ufromfp", "fromfpx", "ufromfpx",
              "fmod", "remainder", "remquo", "copysign", "nan", "nextafter", "nexttoward", "nextup", "nextdown", "canonicalize", "fdim",
              "fmax", "fmin", "fmaximum", "fminimum", "fmaximum_mag", "fminimum_mag", "fmaximum_num", "fminimum_num", "fmaximum_mag_num",
              "fminimum_mag_num", "fma", "totalorder", "totalordermag", "getpayload", "setpayload", "setpayloadsig") +
           fns("fadd", "faddl", "daddl", "fsub", "fsubl", "dsubl", "fmul", "fmull", "dmull", "fdiv", "fdivl", "ddivl", "ffma", "ffmal", "dfmal", "fsqrt", "fsqrtl", "dsqrtl"),
 "setjmp.h": tys("jmp_buf") + macs("setjmp") + fns("longjmp"),
 "signal.h": tys("sig_atomic_t") + fns("signal", "raise") + macs("SIG_DFL", "SIG_ERR", "SIG_IGN", "SIGABRT", "SIGFPE", "SIGILL", "SIGINT", "SIGSEGV", "SIGTERM"),
 "stdalign.h": macs("__alignas_is_defined_or_keywords"),
 "stdarg.h": tys("va_list") + macs("va_start", "va_arg", "va_end", "va_copy"),
 "stdbit.h": macs("__STDC_ENDIAN_LITTLE__", "__STDC_ENDIAN_BIG__", "__STDC_ENDIAN_NATIVE__") +
           [x for b in ("leading_zeros", "leading_ones", "trailing_zeros", "trailing_ones", "first_leading_zero", "first_leading_one",
                        "first_trailing_zero", "first_trailing_one", "count_zeros", "count_ones", "has_single_bit", "bit_width", "bit_floor", "bit_ceil")
            for x in [("stdc_" + b, "macro")] + [("stdc_" + b + s, "function") for s in ("_uc", "_us", "_ui", "_ul", "_ull")]],
 "stdbool.h": macs("bool", "true", "false", "__bool_true_false_are_defined"),
 "stdckdint.h": macs("ckd_add", "ckd_sub", "ckd_mul"),
 "stddef.h": tys("ptrdiff_t", "size_t", "max_align_t", "wchar_t", "nullptr_t") + macs("NULL", "offsetof", "unreachable"),
 "stdint.h": tys("int8_t", "int16_t", "int32_t", "int64_t", "uint8_t", "uint16_t", "uint32_t", "uint64_t", "int_least8_t", "int_least16_t",
           "int_least32_t", "int_least64_t", "uint_least8_t", "uint_least16_t", "uint_least32_t", "uint_least64_t", "int_fast8_t", "int_fast16_t",
           "int_fast32_t", "int_fast64_t", "uint_fast8_t", "uint_fast16_t", "uint_fast32_t", "uint_fast64_t", "intptr_t", "uintptr_t", "intmax_t", "uintmax_t") +
           macs("INT8_MIN", "INT64_MAX", "UINT64_MAX", "INT_LEAST8_MIN", "INT_FAST32_MAX", "INTPTR_MAX", "UINTPTR_MAX", "INTMAX_MAX", "UINTMAX_MAX",
                "PTRDIFF_MIN", "PTRDIFF_MAX", "SIZE_MAX", "SIG_ATOMIC_MIN", "SIG_ATOMIC_MAX", "WCHAR_MIN", "WCHAR_MAX", "WINT_MIN", "WINT_MAX",
                "INT8_C", "INT64_C", "UINT64_C", "INTMAX_C", "UINTMAX_C", "INT32_WIDTH", "UINTPTR_WIDTH", "INTMAX_WIDTH", "SIZE_WIDTH"),
 "stdio.h": tys("FILE", "fpos_t") + macs("BUFSIZ", "EOF", "FOPEN_MAX", "FILENAME_MAX", "L_tmpnam", "SEEK_CUR", "SEEK_END", "SEEK_SET", "TMP_MAX",
           "_IOFBF", "_IOLBF", "_IONBF", "stdin", "stdout", "stderr", "_PRINTF_NAN_LEN_MAX") +
           fns("remove", "rename", "tmpfile", "tmpnam", "fclose", "fflush", "fopen", "freopen", "setbuf", "setvbuf", "fprintf", "fscanf", "printf",
               "scanf", "snprintf", "sprintf", "sscanf", "vfprintf", "vfscanf", "vprintf", "vscanf", "vsnprintf", "vsprintf", "vsscanf", "fgetc",
               "fgets", "fputc", "fputs", "getc", "getchar", "putc", "putchar", "puts", "ungetc", "fread", "fwrite", "fgetpos", "fseek", "fsetpos",
               "ftell", "rewind", "clearerr", "feof", "ferror", "perror"),
 "stdlib.h": tys("div_t", "ldiv_t", "lldiv_t") + macs("EXIT_FAILURE", "EXIT_SUCCESS", "MB_CUR_MAX", "RAND_MAX") +
           fns("atof", "atoi", "atol", "atoll", "strfromd", "strfromf", "strfroml", "strtod", "strtof", "strtold", "strtol", "strtoll", "strtoul",
               "strtoull", "rand", "srand", "aligned_alloc", "calloc", "free", "free_sized", "free_aligned_sized", "malloc", "realloc", "abort",
               "atexit", "at_quick_exit", "exit", "_Exit", "getenv", "quick_exit", "system", "bsearch", "qsort", "abs", "labs", "llabs", "div",
               "ldiv", "lldiv", "mblen", "mbtowc", "wctomb", "mbstowcs", "wcstombs", "memalignment"),
 "stdnoreturn.h": macs("noreturn"),
 "string.h": fns("memcpy", "memccpy", "memmove", "strcpy", "strncpy", "strdup", "strndup", "strcat", "strncat", "memcmp", "strcmp", "strcoll",
           "strncmp", "strxfrm", "memchr", "strchr", "strcspn", "strpbrk", "strrchr", "strspn", "strstr", "strtok", "memset", "memset_explicit",
           "strerror", "strlen"),
 "tgmath.h": macs("acos", "asin", "atan", "atan2", "cos", "sin", "tan", "cosh", "sinh", "tanh", "exp", "exp2", "expm1", "log", "log10", "log1p",
           "log2", "pow", "sqrt", "cbrt", "fabs", "hypot", "ceil", "floor", "round", "trunc", "fmod", "fmax", "fmin", "fma", "copysign", "ldexp", "frexp"),
 "time.h": tys("clock_t", "time_t", "struct tm", "struct timespec") + macs("CLOCKS_PER_SEC", "TIME_UTC") +
           fns("clock", "difftime", "mktime", "timegm", "time", "timespec_get", "timespec_getres", "asctime", "ctime", "gmtime", "gmtime_r",
               "localtime", "localtime_r", "strftime"),
 "uchar.h": tys("char8_t", "char16_t", "char32_t", "mbstate_t") + fns("mbrtoc8", "c8rtomb", "mbrtoc16", "c16rtomb", "mbrtoc32", "c32rtomb"),
 "wchar.h": tys("wint_t", "mbstate_t") + macs("WCHAR_MAX", "WCHAR_MIN", "WEOF") +
           fns("fwprintf", "fwscanf", "swprintf", "swscanf", "vfwprintf", "vfwscanf", "vswprintf", "vswscanf", "vwprintf", "vwscanf", "wprintf",
               "wscanf", "fgetwc", "fgetws", "fputwc", "fputws", "fwide", "getwc", "getwchar", "putwc", "putwchar", "ungetwc", "wcstod", "wcstof",
               "wcstold", "wcstol", "wcstoll", "wcstoul", "wcstoull", "wcscpy", "wcsncpy", "wmemcpy", "wmemmove", "wcscat", "wcsncat", "wcscmp",
               "wcscoll", "wcsncmp", "wcsxfrm", "wmemcmp", "wcschr", "wcscspn", "wcspbrk", "wcsrchr", "wcsspn", "wcsstr", "wcstok", "wmemchr",
               "wcslen", "wmemset", "wcsftime", "btowc", "wctob", "mbsinit", "mbrlen", "mbrtowc", "wcrtomb", "mbsrtowcs", "wcsrtombs"),
 "wctype.h": tys("wctrans_t", "wctype_t") + fns("iswalnum", "iswalpha", "iswblank", "iswcntrl", "iswdigit", "iswgraph", "iswlower", "iswprint",
           "iswpunct", "iswspace", "iswupper", "iswxdigit", "iswctype", "wctype", "towlower", "towupper", "towctrans", "wctrans"),
}
OPTIONAL_NOT_PROVIDED = {"complex.h": "__STDC_NO_COMPLEX__", "stdatomic.h": "__STDC_NO_ATOMICS__", "threads.h": "__STDC_NO_THREADS__"}


def slug(h):
    return h[:-2]


def main():
    lang = [{"id": "lang.%s.%s" % (area, n), "area": area, "ref": ref, "title": t} for area, items in LANG.items() for (n, ref, t) in items]
    pp = [{"id": "pp." + n, "area": "pp", "ref": ref, "title": t} for (n, ref, t) in PP]
    libc = []
    seen = set()
    for h, syms in LIBC.items():
        for (n, kind) in syms:
            fid = "libc.%s.%s" % (slug(h), n.replace(" ", "_"))
            if fid in seen:
                continue
            seen.add(fid)
            libc.append({"id": fid, "header": h, "symbol": n, "kind": kind})
    (HERE / "catalog" / "lang.json").write_text(json.dumps({"features": lang}, indent=1) + "\n")
    (HERE / "catalog" / "pp.json").write_text(json.dumps({"features": pp}, indent=1) + "\n")
    (HERE / "catalog" / "libc.json").write_text(json.dumps({"features": libc, "optional_not_provided": OPTIONAL_NOT_PROVIDED}, indent=1) + "\n")
    print("lang %d, pp %d, libc %d symbols in %d headers" % (len(lang), len(pp), len(libc), len(LIBC)))


if __name__ == "__main__":
    main()
