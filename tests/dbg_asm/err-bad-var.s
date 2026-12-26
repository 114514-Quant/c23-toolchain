# A malformed .dbg_var location must be a parse error.
	.file 1 "err.s"
	.text
	.dbg_var x, Tint, magic, 1
