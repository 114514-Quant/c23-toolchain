/* <bits/features.h> — LOCKED (Leader-owned, phase 2 / ELEC-500). Feature-test logic shared by the
 * standard headers: POSIX / GNU declarations that are not part of ISO C are visible unless the
 * program is compiled in a strict ISO mode (`-std=c11`, `-std=c17`, `-std=c23`, which predefine
 * __STRICT_ANSI__) without asking for them with _POSIX_C_SOURCE, _XOPEN_SOURCE, _GNU_SOURCE,
 * _DEFAULT_SOURCE or _BSD_SOURCE. The default dialect (gnu23) and -std=gnuNN see everything. */
#ifndef _C23_BITS_FEATURES_H
#define _C23_BITS_FEATURES_H
#if !defined(__STRICT_ANSI__) || defined(_POSIX_C_SOURCE) || defined(_XOPEN_SOURCE) || \
    defined(_GNU_SOURCE) || defined(_DEFAULT_SOURCE) || defined(_BSD_SOURCE)
#define __C23_POSIX_VISIBLE 1
#else
#define __C23_POSIX_VISIBLE 0
#endif
#endif
