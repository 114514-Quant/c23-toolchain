/* dfp_front_show.h — byte-dump helpers for the PH3-DFP-FRONT e2e tests.
 *
 * Same readout contract as dfp_show.h (PH3-DFP-LITERAL): the object
 * representation of a decimal floating value is memcpy'd and printed as
 * hex bytes in address order, matching scripts/p3/dfp_literal_oracle.py.
 * Values here flow through front-end operations (arithmetic, conversions,
 * increment, compound assignment, static initializers), never through the
 * runtime's own printf-style formatting. */
#ifndef DFP_FRONT_SHOW_H
#define DFP_FRONT_SHOW_H

#include <stdio.h>
#include <string.h>

static void show32(const char *tag, _Decimal32 x)
{
	unsigned char b[4];

	memcpy(b, &x, sizeof b);
	printf("%s %02x%02x%02x%02x\n", tag, b[0], b[1], b[2], b[3]);
}

static void show64(const char *tag, _Decimal64 x)
{
	unsigned char b[8];
	int i;

	memcpy(b, &x, sizeof b);
	printf("%s ", tag);
	for (i = 0; i < (int)sizeof b; i++)
		printf("%02x", b[i]);
	printf("\n");
}

static void show128(const char *tag, _Decimal128 x)
{
	unsigned char b[16];
	int i;

	memcpy(b, &x, sizeof b);
	printf("%s ", tag);
	for (i = 0; i < (int)sizeof b; i++)
		printf("%02x", b[i]);
	printf("\n");
}

#endif /* DFP_FRONT_SHOW_H */
