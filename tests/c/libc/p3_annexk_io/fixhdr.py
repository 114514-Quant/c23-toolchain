import re, glob
C = {
 'gmtime_s_basic.c': '/* K.3.8.3.4 gmtime_s: converts the calendar time to a UTC broken-down time in *result (p4-p5) */',
 'gmtime_s_viol.c': '/* K.3.8.3.4p2-p3 gmtime_s runtime constraints: null timer and null result are violations; NULL is returned */',
 'fopen_s_viol_null.c': '/* K.3.5.2.1p2 fopen_s runtime constraints: null streamptr, null mode, and null filename are violations; errno is set and *streamptr is NULL */',
 'fwprintf_viol_n.c': '/* K.3.9.2.1p2 fwprintf_s / K.3.9.2.13p2 wprintf_s runtime constraints: %n in the format is a violation */',
 'fwscanf_s_basic.c': '/* K.3.9.2.2 fwscanf_s: reads wide formatted data from a stream */',
 'fwscanf_s_viol.c': '/* K.3.9.2.2p2 fwscanf_s runtime constraints: a null receiving pointer and a null format are violations */',
 'printf_s_viol_null.c': '/* K.3.5.3.3p2 printf_s / K.3.5.3.2p2 fprintf_s runtime constraints: null format, null stream, and a null %s argument are violations */',
 'snprintf_s_basic.c': '/* K.3.5.3.6p5-p6 snprintf_s: truncation to n-1 characters plus a null terminator is not a violation */',
 'sprintf_s_basic.c': '/* K.3.5.3.7p4 sprintf_s: writes formatted output plus a null terminator */',
 'sprintf_s_overflow.c': '/* K.3.5.3.7p5 sprintf_s runtime constraint: output that does not fit in n characters is a violation; s[0] is set to null */',
 'swprintf_s_overflow.c': '/* K.3.9.2.4p2 swprintf_s runtime constraint: output that does not fit in n wide characters is a violation; s[0] is set to null */',
 'swprintf_s_basic.c': '/* K.3.9.2.4 swprintf_s: writes wide formatted output plus a null terminator */',
 'tmpnam_s_basic.c': '/* K.3.5.1.2 tmpnam_s: generates a name into a buffer of at least L_tmpnam_s; a too-small maxsize is a violation (p2-p3) */',
 'vfwprintf_s_forms.c': '/* K.3.9.2.6 vfwprintf_s and K.3.9.2.9 vswprintf_s: va_list forms write the same output as fwprintf_s/swprintf_s */',
 'vswscanf_s_forms.c': '/* K.3.9.2.10 vswscanf_s and K.3.9.2.12 vwscanf_s: va_list forms of the wide formatted input functions */',
 'vfscanf_s_forms.c': '/* K.3.5.3.15 vsscanf_s / K.3.5.3.10 vfscanf_s / K.3.5.3.12 vscanf_s: va_list forms of the narrow formatted input functions */',
 'wcrtomb_s_basic.c': '/* K.3.9.4.1.2 wcrtomb_s: *retval receives the number of bytes stored; a null wide character stores one null byte; s == NULL with smax == 0 is a length query */',
 'wcrtomb_s_viol.c': '/* K.3.9.4.1.2p2 wcrtomb_s runtime constraints: smax == 0 with non-null s, null ps, and null retval are violations; *retval is set to (size_t)-1 and the buffer is untouched */',
 'wctomb_s_basic.c': '/* K.3.6.4.1 wctomb_s: converts a wide character; *status receives the byte count; s == NULL resets the conversion state */',
 'wctomb_s_viol.c': '/* K.3.6.4.1 wctomb_s runtime constraints: null size and a too-small s are violations */',
 'sscanf_s_matchfail.c': '/* K.3.5.3.8p5 sscanf_s: a size argument too small for the receiving object is a matching failure, not a runtime constraint */',
}
import os
for f in sorted(glob.glob('*.c')):
    base = os.path.basename(f)
    if base not in C: continue
    lines = open(f).read().split('\n')
    # drop an existing stale "/* K." header line
    lines = [l for l in lines if not (l.startswith('/* K.') and l.endswith('*/') and len(l) < 400)]
    i = 0
    while i < len(lines) and lines[i].startswith('//'): i += 1
    lines.insert(i, C[base])
    open(f, 'w').write('\n'.join(lines))
    print('OK', base)
