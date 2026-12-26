# Negative: a bit-field that does not fit in the record
# (bitOffset 20 + width 20 = 40 > 8 * 4) must be rejected by the assembler.
	.file 1 "err-bad-bitfield.s"
	.text
	.dbg_type Tint, base, int, 4, 5
	.dbg_type Tbad, struct, bad, 4, 1, a:Tint@0:20:20
