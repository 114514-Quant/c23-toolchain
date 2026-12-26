# A malformed member spec must be a parse error.
	.file 1 "err.s"
	.text
	.dbg_type Tint, base, int, 4, 5
	.dbg_type Ts, struct, S, 4, 1, aTint@0
