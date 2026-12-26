/* <getopt.h> — GNU command line option parser (phase 2, ELEC-500, task
 * PH2-POSIX-UNISTD).  Declares getopt_long()/getopt_long_only() and the
 * long-option table; getopt() itself and the optarg/optind/opterr/optopt
 * variables are declared by <unistd.h> (POSIX puts them there).
 */
#ifndef _GETOPT_H
#define _GETOPT_H

#include <unistd.h>

#ifdef __cplusplus
extern "C" {
#endif

/* has_arg values for struct option. */
#define no_argument         0
#define required_argument   1
#define optional_argument   2

struct option {
    const char *name;   /* long option name, without the leading "--"   */
    int         has_arg; /* no_argument, required_argument, optional_argument */
    int        *flag;   /* NULL: getopt_long returns val; else *flag = val and it returns 0 */
    int         val;    /* value to return / store                       */
};

/* Like getopt(), but also accepts long options --name[=arg] matching the
 * longopts table.  When longidx is not NULL, *longidx receives the index of
 * the matched entry. */
int getopt_long(int argc, char *const argv[], const char *optstring,
                const struct option *longopts, int *longidx);

/* Like getopt_long(), but a single-dash form -name is also matched against
 * the long options first. */
int getopt_long_only(int argc, char *const argv[], const char *optstring,
                     const struct option *longopts, int *longidx);

#ifdef __cplusplus
}
#endif

#endif /* !_GETOPT_H */
