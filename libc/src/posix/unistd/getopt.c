#define _DEFAULT_SOURCE 1
/* getopt.c — POSIX getopt() and the GNU getopt_long()/getopt_long_only().
 * lean-c23 phase 2 (ELEC-500), task PH2-POSIX-UNISTD.
 *
 * Semantics follow glibc: argv is permuted so that all options come first
 * (unless the optstring starts with '+' or POSIXLY_CORRECT is set, or it
 * starts with '-' and non-options are returned as arguments with value 1);
 * a leading ':' makes errors silent and returns ':' instead of '?'.
 */
#include <unistd.h>
#include <getopt.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

char *optarg = 0;
int   optind = 1;
int   opterr = 1;
int   optopt = 0;

/* pending characters of the current "-abc" cluster (0 = none) */
static char *nextchar = 0;
/* POSIXLY_CORRECT: 0 = not checked yet, 1 = set, 2 = unset */
static int posixly = 0;

static int is_option(const char *s)
{
	return s != 0 && s[0] == '-' && s[1] != '\0';
}

static int long_match(const struct option *longopts, const char *name,
		      size_t namelen);

/* Number of argv elements the option element av[j] consumes: 1, or 2 when
 * the option takes a separate argument (a short cluster whose option
 * character requires one and has none attached, or a long option with a
 * required argument and no "=value").  Used by the permutation to keep an
 * option and its argument together. */
static int opt_span(int argc, char *const argv[], int j, const char *optstring,
		    const struct option *longopts)
{
	const char *s = argv[j];

	if (s[0] == '-' && s[1] == '-' && s[2] != '\0') {
		/* long option */
		const char *eq = strchr(s + 2, '=');

		if (eq == 0 && longopts != 0 && j + 1 < argc && argv[j + 1] != 0) {
			int idx = long_match(longopts, s + 2, strlen(s + 2));

			if (idx >= 0 && longopts[idx].has_arg == required_argument)
				return 2;
		}
		return 1;
	}
	/* short cluster: the element consumes the next argv element when an
	 * option character with a required argument ends the cluster */
	for (const char *p = s + 1; *p != '\0'; p++) {
		const char *q = strchr(optstring, *p);

		if (q == 0 || *p == ':')
			return 1;          /* invalid option: errors out */
		if (q[1] == ':') {
			if (q[2] == ':')
				return 1;  /* optional argument */
			if (p[1] != '\0')
				return 1;  /* attached: -oARG */
			if (j + 1 >= argc || argv[j + 1] == 0)
				return 1;  /* missing argument: errors out */
			return 2;          /* separate: -o ARG */
		}
	}
	return 1;
}

static void rev(char **av, int i, int k)
{
	while (i < k) {
		char *t = av[i];

		av[i] = av[k];
		av[k] = t;
		i++;
		k--;
	}
}

static void opterr_msg(const char *prog, const char *fmt, const char *a, int c)
{
	if (opterr && prog != 0) {
		if (a != 0)
			fprintf(stderr, fmt, prog, a);
		else
			fprintf(stderr, fmt, prog, c);
	}
}

/* Parse one option character out of the current cluster; `nextchar' points
 * just past the character (or is 0 / at NUL when the cluster is exhausted).
 * Returns the option character, '?' (error), ':' (missing argument, silent
 * mode). */
static int short_option(int argc, char *const argv[], const char *optstring,
			int colon, char c)
{
	const char *p = strchr(optstring, c);
	int attached = nextchar != 0 && *nextchar != '\0';

	if (p == 0 || c == ':') {
		optopt = c;
		if (colon)
			return ':';
		opterr_msg(argv[0], "%s: invalid option -- '%c'\n", 0, c);
		return '?';
	}
	if (p[1] == ':') {
		/* the option takes an argument */
		if (attached) {                   /* attached: -oARG */
			optarg = nextchar;
			optind++;
			nextchar = 0;
			return c;
		}
		if (p[2] == ':') {                /* optional argument, none given */
			optarg = 0;
			optind++;
			nextchar = 0;
			return c;
		}
		if (optind + 1 < argc) {          /* separate argument */
			optarg = (char *)argv[optind + 1];
			optind += 2;
			nextchar = 0;
			return c;
		}
		/* missing argument */
		optopt = c;
		if (colon)
			return ':';
		opterr_msg(argv[0], "%s: option requires an argument -- '%c'\n", 0, c);
		return '?';
	}
	/* no argument: advance to the next element when the cluster is done */
	if (!attached) {
		optind++;
		nextchar = 0;
	}
	return c;
}

static int getopt_core(int argc, char *const argv[], const char *optstring,
		       const struct option *longopts, int mode)
{
	int colon = 0;
	const char *os = optstring;
	char **av = (char **)argv;

	if (os[0] == '+' || os[0] == '-') {
		mode = (os[0] == '+') ? 1 : 2;
		os++;
	}
	if (os[0] == ':') {
		colon = 1;
		os++;
	}
	if (mode == 0 && posixly == 0)
		posixly = (getenv("POSIXLY_CORRECT") != 0) ? 1 : 2;
	if (mode == 0 && posixly == 1)
		mode = 1;

	for (;;) {
		char c;

		if (nextchar == 0 || *nextchar == '\0') {
			int j;

			if (optind >= argc || av[optind] == 0)
				return -1;
			if (mode == 2 && !is_option(av[optind])) {
				optarg = av[optind];
				optind++;
				return 1;
			}
			if (av[optind][0] != '-' || av[optind][1] == '\0') {
				/* a non-option */
				int end;

				if (mode != 0)
					return -1;
				/* permutation: rotate the next option block
				 * (the option element and its separate
				 * argument, if any) in front of the run of
				 * non-options that follows it, so that
				 * options come first while the operands keep
				 * their relative order */
				j = optind + 1;
				while (j < argc && !is_option(av[j]))
					j++;
				if (j >= argc)
					return -1;   /* only operands left */
				end = j + opt_span(argc, av, j, os, longopts);
				{
					int d = j - optind;

					rev(av, optind, optind + d - 1);
					rev(av, optind + d, end - 1);
					rev(av, optind, end - 1);
				}
				continue;
			}
			if (av[optind][1] == '-' && av[optind][2] == '\0') {
				/* "--" ends option parsing */
				optind++;
				return -1;
			}
			nextchar = av[optind] + 1;
		}
		c = *nextchar++;
		return short_option(argc, argv, os, colon, c);
	}
}

int getopt(int argc, char *const argv[], const char *optstring)
{
	if (optind == 0) {
		optind = 1;
		nextchar = 0;
	}
	return getopt_core(argc, argv, optstring, 0, 0);
}

/* Match `name' (length namelen, not NUL-terminated) against the long option
 * table.  Returns the index, -1 for no match, -2 for an ambiguous prefix. */
static int long_match(const struct option *longopts, const char *name, size_t namelen)
{
	int i, hit = -1, nmatch = 0;

	if (longopts == 0)
		return -1;
	for (i = 0; longopts[i].name != 0; i++)
		if (strncmp(longopts[i].name, name, namelen) == 0
		    && longopts[i].name[namelen] == '\0')
			return i;                       /* exact match */
	for (i = 0; longopts[i].name != 0; i++)
		if (strncmp(longopts[i].name, name, namelen) == 0) {
			hit = i;
			nmatch++;
		}
	return nmatch == 1 ? hit : (nmatch > 1 ? -2 : -1);
}

/* dashdash: 1 = the "--name" form, 0 = the single-dash "-name" long form.
 * Returns -3 when there is no long match and the caller should fall back to
 * short-option parsing. */
static int long_option(int argc, char *const argv[], const struct option *longopts,
		       int *longidx, const char *name, int dashdash)
{
	const char *eq = strchr(name, '=');
	size_t namelen = (eq != 0) ? (size_t)(eq - name) : strlen(name);
	int idx = long_match(longopts, name, namelen);
	const struct option *p;

	if (idx == -2) {
		opterr_msg(argv[0], "%s: option '--%s' is ambiguous\n", name, 0);
		optopt = 0;
		return '?';
	}
	if (idx == -1) {
		if (dashdash) {
			char buf[64];
			size_t n = namelen < sizeof buf - 1 ? namelen : sizeof buf - 1;

			memcpy(buf, name, n);
			buf[n] = '\0';
			opterr_msg(argv[0], "%s: unrecognized option '--%s'\n", buf, 0);
			optopt = 0;
			return '?';
		}
		return -3;
	}
	p = &longopts[idx];
	if (p->has_arg != no_argument) {
		if (eq != 0)
			optarg = (char *)eq + 1;
		else if (p->has_arg == required_argument) {
			if (optind + 1 < argc && argv[optind + 1] != 0) {
				optarg = (char *)argv[optind + 1];
				optind += 2;
			} else {
				opterr_msg(argv[0], "%s: option '--%s' requires an argument\n",
					   p->name, 0);
				optopt = 0;
				return '?';
			}
		} else
			optarg = 0;
	} else {
		if (eq != 0) {
			opterr_msg(argv[0], "%s: option '--%s' doesn't allow an argument\n",
				   p->name, 0);
			optopt = 0;
			return '?';
		}
	}
	if (longidx != 0)
		*longidx = idx;
	optind++;
	if (p->flag != 0) {
		*p->flag = p->val;
		return 0;
	}
	return p->val;
}

static int getopt_long_core(int argc, char *const argv[], const char *optstring,
			    const struct option *longopts, int *longidx, int long_only)
{
	if (optind == 0) {
		optind = 1;
		nextchar = 0;
	}
	if ((nextchar == 0 || *nextchar == '\0') && optind < argc && argv[optind] != 0) {
		const char *elem = argv[optind];

		if (elem[0] == '-' && elem[1] == '-' && elem[2] != '\0')
			return long_option(argc, argv, longopts, longidx, elem + 2, 1);
		if (long_only && elem[0] == '-' && elem[1] != '\0' && elem[1] != '-') {
			int r = long_option(argc, argv, longopts, longidx, elem + 1, 0);

			if (r != -3)
				return r;
			/* no long match: parse as a short-option cluster */
		}
	}
	return getopt_core(argc, argv, optstring, longopts, 0);
}

int getopt_long(int argc, char *const argv[], const char *optstring,
		const struct option *longopts, int *longidx)
{
	return getopt_long_core(argc, argv, optstring, longopts, longidx, 0);
}

int getopt_long_only(int argc, char *const argv[], const char *optstring,
		     const struct option *longopts, int *longidx)
{
	return getopt_long_core(argc, argv, optstring, longopts, longidx, 1);
}
