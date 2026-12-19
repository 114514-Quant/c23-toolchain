/-
  Tests.Unit.Literal — unit test group "literal": integer / floating / character / string literal
  evaluation and correct rounding (§6.4.4, §6.4.5), and pp-number → token conversion (phases 5–7).

  These vectors are the acceptance standard for C23.Lex.Literal (Wave 2 must match them exactly):

  * parseIntLiteral returns (value, decimal?, u-suffix?, size-suffix). Digit separators `'` may
    appear between the digits of any base. Anything that is not an integer constant — `08`, `0x`,
    `0b2`, `42uu`, a trailing `'`, floating spellings — yields `none`.
  * parseFloatLiteral returns the EXACT value `mant * base^exp`, normalised so that `mant` is the
    digit sequence read with the `.` removed and `exp` counts the remaining places:
      decimal:  exp = written exponent − (# fraction digits)
      hex:      exp = p-exponent − 4·(# fraction hex digits)
  * rounding is to nearest, ties to even; overflow → the +inf pattern of the target format;
    underflow → 0. x87-80 has an explicit integer bit (bit 63) and a 15-bit exponent (bias 16383).
-/
import C23.Test.Unit
import C23.Lex.Literal
import C23.Lex.PPTok

namespace Tests.Unit.Literal
open C23 C23.Test

private def pint (s : String) : Option (Nat × Bool × Bool × IntSize) := Lex.parseIntLiteral s
private def pflt (s : String) : Option (FloatConst × FloatSuffix) := Lex.parseFloatLiteral s
private def fc (mant : Nat) (e : Int) (b2 : Bool) : FloatConst := { mant := mant, exp := e, base2 := b2 }
/-- Character-constant vectors: `none` = the spelling must be rejected. -/
private def chc (s : String) : Option (Encoding × Int) := (Lex.evalCharConst {} s).toOption
/-- String-literal vectors: code units as a list, `none` = the spelling must be rejected. -/
private def ssc (s : String) : Option (Encoding × List Nat) :=
  (Lex.evalStringLit {} s).toOption.map (fun p => (p.1, p.2.toList))
private def pt (k : PPKind) (t : String) : PPToken := { kind := k, text := t }
/-- convertTokens on hand-built pp-tokens: kinds of the resulting tokens ([] = rejected). -/
private def convT (ts : Array PPToken) : List TokKind :=
  match Lex.convertTokens ts with
  | .ok a => a.toList.map (·.kind)
  | .error _ => []
/-- Encoding and code units of the first token produced for these pp-tokens. -/
private def firstStr (ts : Array PPToken) : Option (Encoding × List Nat) :=
  match Lex.convertTokens ts with
  | .ok a => match a.toList with
    | { kind := .strLit e us, .. } :: _ => some (e, us.toList)
    | _ => none
  | .error _ => none
private def cat2 (a b : String) : Option (Encoding × List Nat) := firstStr #[pt .strLit a, pt .strLit b]
private def cat3 (a b c : String) : Option (Encoding × List Nat) :=
  firstStr #[pt .strLit a, pt .strLit b, pt .strLit c]

def group : Group := { name := "literal", cases := cases }
where
  cases : List Case := [
    eq "lit: int dec 42" (fun _ => pint "42") (some (42, true, false, IntSize.none)),
    eq "lit: int dec 0" (fun _ => pint "0") (some (0, false, false, IntSize.none)),
    eq "lit: int dec separators" (fun _ => pint "1'000'000") (some (1000000, true, false, IntSize.none)),
    eq "lit: int dec u64 max" (fun _ => pint "18446744073709551615") (some (18446744073709551615, true, false, IntSize.none)),
    eq "lit: int dec above u64" (fun _ => pint "99999999999999999999") (some (99999999999999999999, true, false, IntSize.none)),
    eq "lit: int oct 0755" (fun _ => pint "0755") (some (493, false, false, IntSize.none)),
    eq "lit: int oct 00" (fun _ => pint "00") (some (0, false, false, IntSize.none)),
    eq "lit: int oct 017" (fun _ => pint "017") (some (15, false, false, IntSize.none)),
    eq "lit: int hex 0x0" (fun _ => pint "0x0") (some (0, false, false, IntSize.none)),
    eq "lit: int hex f" (fun _ => pint "0xFF") (some (255, false, false, IntSize.none)),
    eq "lit: int hex mixed case" (fun _ => pint "0xdeadBEEF") (some (3735928559, false, false, IntSize.none)),
    eq "lit: int hex separators" (fun _ => pint "0x1'F") (some (31, false, false, IntSize.none)),
    eq "lit: int hex u64 max" (fun _ => pint "0xFFFFFFFFFFFFFFFF") (some (18446744073709551615, false, false, IntSize.none)),
    eq "lit: int bin 0b1010" (fun _ => pint "0b1010") (some (10, false, false, IntSize.none)),
    eq "lit: int bin separators" (fun _ => pint "0B1111'0000") (some (240, false, false, IntSize.none)),
    eq "lit: suf u" (fun _ => pint "42u") (some (42, true, true, IntSize.none)),
    eq "lit: suf U" (fun _ => pint "42U") (some (42, true, true, IntSize.none)),
    eq "lit: suf l" (fun _ => pint "42l") (some (42, true, false, IntSize.long)),
    eq "lit: suf L" (fun _ => pint "42L") (some (42, true, false, IntSize.long)),
    eq "lit: suf ll" (fun _ => pint "42ll") (some (42, true, false, IntSize.llong)),
    eq "lit: suf LL" (fun _ => pint "42LL") (some (42, true, false, IntSize.llong)),
    eq "lit: suf ul" (fun _ => pint "42ul") (some (42, true, true, IntSize.long)),
    eq "lit: suf lu" (fun _ => pint "42lu") (some (42, true, true, IntSize.long)),
    eq "lit: suf ull" (fun _ => pint "42ull") (some (42, true, true, IntSize.llong)),
    eq "lit: suf llu" (fun _ => pint "42llu") (some (42, true, true, IntSize.llong)),
    eq "lit: suf llU" (fun _ => pint "42llU") (some (42, true, true, IntSize.llong)),
    eq "lit: suf wb" (fun _ => pint "42wb") (some (42, true, false, IntSize.bitInt)),
    eq "lit: suf WB" (fun _ => pint "42WB") (some (42, true, false, IntSize.bitInt)),
    eq "lit: suf uwb" (fun _ => pint "42uwb") (some (42, true, true, IntSize.bitInt)),
    eq "lit: suf wbU" (fun _ => pint "42wbU") (some (42, true, true, IntSize.bitInt)),
    eq "lit: suf hex ull" (fun _ => pint "0x10ull") (some (16, false, true, IntSize.llong)),
    eq "lit: int invalid 42uu" (fun _ => pint "42uu") none,
    eq "lit: int invalid 42lll" (fun _ => pint "42lll") none,
    eq "lit: int invalid 08" (fun _ => pint "08") none,
    eq "lit: int invalid 0x" (fun _ => pint "0x") none,
    eq "lit: int invalid 0xG" (fun _ => pint "0xG") none,
    eq "lit: int invalid 0b2" (fun _ => pint "0b2") none,
    eq "lit: int invalid 1e3" (fun _ => pint "1e3") none,
    eq "lit: int invalid 1.5" (fun _ => pint "1.5") none,
    eq "lit: int invalid 1p2" (fun _ => pint "1p2") none,
    eq "lit: int invalid 1.0f" (fun _ => pint "1.0f") none,
    eq "lit: int invalid 1f" (fun _ => pint "1f") none,
    eq "lit: int invalid 42'" (fun _ => pint "42'") none,
    eq "lit: int invalid empty" (fun _ => pint "") none,
    eq "lit: int invalid 0b" (fun _ => pint "0b") none,
    eq "lit: int invalid 1'" (fun _ => pint "1'") none,

    eq "lit: flt 1.5" (fun _ => pflt "1.5") (some ({ mant := 15, exp := -1, base2 := false }, FloatSuffix.none)),
    eq "lit: flt 2." (fun _ => pflt "2.") (some ({ mant := 2, exp := 0, base2 := false }, FloatSuffix.none)),
    eq "lit: flt .5" (fun _ => pflt ".5") (some ({ mant := 5, exp := -1, base2 := false }, FloatSuffix.none)),
    eq "lit: flt 0.25" (fun _ => pflt "0.25") (some ({ mant := 25, exp := -2, base2 := false }, FloatSuffix.none)),
    eq "lit: flt 1e3" (fun _ => pflt "1e3") (some ({ mant := 1, exp := 3, base2 := false }, FloatSuffix.none)),
    eq "lit: flt 1E+5" (fun _ => pflt "1E+5") (some ({ mant := 1, exp := 5, base2 := false }, FloatSuffix.none)),
    eq "lit: flt 1e-3" (fun _ => pflt "1e-3") (some ({ mant := 1, exp := -3, base2 := false }, FloatSuffix.none)),
    eq "lit: flt 1.5e2" (fun _ => pflt "1.5e2") (some ({ mant := 15, exp := 1, base2 := false }, FloatSuffix.none)),
    eq "lit: flt 0.0" (fun _ => pflt "0.0") (some ({ mant := 0, exp := -1, base2 := false }, FloatSuffix.none)),
    eq "lit: flt separators" (fun _ => pflt "1'000.5") (some ({ mant := 10005, exp := -1, base2 := false }, FloatSuffix.none)),
    eq "lit: flt suffix f" (fun _ => pflt "3.14f") (some ({ mant := 314, exp := -2, base2 := false }, FloatSuffix.f)),
    eq "lit: flt suffix F" (fun _ => pflt "2.F") (some ({ mant := 2, exp := 0, base2 := false }, FloatSuffix.f)),
    eq "lit: flt suffix l" (fun _ => pflt "1.5l") (some ({ mant := 15, exp := -1, base2 := false }, FloatSuffix.l)),
    eq "lit: flt suffix L" (fun _ => pflt "1.5L") (some ({ mant := 15, exp := -1, base2 := false }, FloatSuffix.l)),
    eq "lit: flt hex 0x1p0" (fun _ => pflt "0x1p0") (some ({ mant := 1, exp := 0, base2 := true }, FloatSuffix.none)),
    eq "lit: flt hex 0x1.8p3" (fun _ => pflt "0x1.8p3") (some ({ mant := 24, exp := -1, base2 := true }, FloatSuffix.none)),
    eq "lit: flt hex 0xA.8p-1" (fun _ => pflt "0xA.8p-1") (some ({ mant := 168, exp := -5, base2 := true }, FloatSuffix.none)),
    eq "lit: flt hex 0x.8p2" (fun _ => pflt "0x.8p2") (some ({ mant := 8, exp := -2, base2 := true }, FloatSuffix.none)),
    eq "lit: flt hex 0x1P2F" (fun _ => pflt "0x1P2F") (some ({ mant := 1, exp := 2, base2 := true }, FloatSuffix.f)),
    eq "lit: flt invalid 0x1.8" (fun _ => pflt "0x1.8") none,
    eq "lit: flt invalid 1e" (fun _ => pflt "1e") none,
    eq "lit: flt invalid 1e+" (fun _ => pflt "1e+") none,
    eq "lit: flt invalid 1.0wb" (fun _ => pflt "1.0wb") none,
    eq "lit: flt invalid 1.0e" (fun _ => pflt "1.0e") none,
    eq "lit: flt invalid 1p" (fun _ => pflt "1p") none,
    eq "lit: flt integer spelling is not a float" (fun _ => pflt "42") none,

    -- Exact decimal/base-2 constants rounded to binary64 (verified against libm).
    eq "lit: todouble 0.0" (fun _ => Lex.roundToDouble (fc 0 0 false)) 0x0000000000000000,
    eq "lit: todouble 0.5" (fun _ => Lex.roundToDouble (fc 5 (-1) false)) 0x3FE0000000000000,
    eq "lit: todouble 0.1" (fun _ => Lex.roundToDouble (fc 1 (-1) false)) 0x3FB999999999999A,
    eq "lit: todouble 0.3" (fun _ => Lex.roundToDouble (fc 3 (-1) false)) 0x3FD3333333333333,
    eq "lit: todouble 1e23" (fun _ => Lex.roundToDouble (fc 1 23 false)) 0x44B52D02C7E14AF6,
    eq "lit: todouble 1e308" (fun _ => Lex.roundToDouble (fc 1 308 false)) 0x7FE1CCF385EBC8A0,
    eq "lit: todouble 1e309" (fun _ => Lex.roundToDouble (fc 1 309 false)) 0x7FF0000000000000,
    eq "lit: todouble 1e-320" (fun _ => Lex.roundToDouble (fc 1 (-320) false)) 0x00000000000007E8,
    eq "lit: todouble 2^-1074" (fun _ => Lex.roundToDouble (fc 1 (-1074) true)) 0x0000000000000001,
    eq "lit: todouble 2^-1075" (fun _ => Lex.roundToDouble (fc 1 (-1075) true)) 0x0000000000000000,
    eq "lit: todouble 2^-1074*1.5" (fun _ => Lex.roundToDouble (fc 3 (-1075) true)) 0x0000000000000002,
    eq "lit: todouble 2^52" (fun _ => Lex.roundToDouble (fc 1 52 true)) 0x4330000000000000,
    eq "lit: todouble 2^53+1" (fun _ => Lex.roundToDouble (fc 9007199254740993 0 false)) 0x4340000000000000,
    eq "lit: todouble DBL_MAX" (fun _ => Lex.roundToDouble (fc 9007199254740991 971 true)) 0x7FEFFFFFFFFFFFFF,
    eq "lit: todouble 2^1024" (fun _ => Lex.roundToDouble (fc 1 1024 true)) 0x7FF0000000000000,
    eq "lit: todouble 2^-1022" (fun _ => Lex.roundToDouble (fc 1 (-1022) true)) 0x0010000000000000,
    eq "lit: todouble 2^-1023" (fun _ => Lex.roundToDouble (fc 1 (-1023) true)) 0x0008000000000000,
    eq "lit: todouble overflow tie (2^54-1)*2^970" (fun _ => Lex.roundToDouble (fc 18014398509481983 970 true)) 0x7FF0000000000000,
    eq "lit: todouble 0.75" (fun _ => Lex.roundToDouble (fc 24 (-1) true)) 0x4028000000000000,

    -- Rounded to binary32.
    eq "lit: tofloat 0.1" (fun _ => Lex.roundToFloat (fc 1 (-1) false)) 0x3DCCCCCD,
    eq "lit: tofloat 0.5" (fun _ => Lex.roundToFloat (fc 5 (-1) false)) 0x3F000000,
    eq "lit: tofloat 0.3" (fun _ => Lex.roundToFloat (fc 3 (-1) false)) 0x3E99999A,
    eq "lit: tofloat 1e-45" (fun _ => Lex.roundToFloat (fc 1 (-45) false)) 0x00000001,
    eq "lit: tofloat 1e-46" (fun _ => Lex.roundToFloat (fc 1 (-46) false)) 0x00000000,
    eq "lit: tofloat 2^-149" (fun _ => Lex.roundToFloat (fc 1 (-149) true)) 0x00000001,
    eq "lit: tofloat 2^-150" (fun _ => Lex.roundToFloat (fc 1 (-150) true)) 0x00000000,
    eq "lit: tofloat FLT_MAX" (fun _ => Lex.roundToFloat (fc 16777215 104 true)) 0x7F7FFFFF,
    eq "lit: tofloat 2^128" (fun _ => Lex.roundToFloat (fc 1 128 true)) 0x7F800000,
    eq "lit: tofloat 1e39" (fun _ => Lex.roundToFloat (fc 1 39 false)) 0x7F800000,
    eq "lit: tofloat 2^24+1" (fun _ => Lex.roundToFloat (fc 16777217 0 false)) 0x4B800000,
    eq "lit: tofloat 65504.0" (fun _ => Lex.roundToFloat (fc 65504 0 false)) 0x477FE000,

    -- Rounded to x87 80-bit extended (explicit integer bit, bias 16383).
    eq "lit: tox87 0.0" (fun _ => Lex.roundToX87 (fc 0 0 false)) 0x00000000000000000000,
    eq "lit: tox87 0.5" (fun _ => Lex.roundToX87 (fc 5 (-1) false)) 0x3FFE8000000000000000,
    eq "lit: tox87 1.0" (fun _ => Lex.roundToX87 (fc 1 0 false)) 0x3FFF8000000000000000,
    eq "lit: tox87 2.0" (fun _ => Lex.roundToX87 (fc 2 0 false)) 0x40008000000000000000,
    eq "lit: tox87 0.1" (fun _ => Lex.roundToX87 (fc 1 (-1) false)) 0x3FFBCCCCCCCCCCCCCCCD,
    eq "lit: tox87 1e23" (fun _ => Lex.roundToX87 (fc 1 23 false)) 0x404BA968163F0A57B400,
    eq "lit: tox87 1e4932" (fun _ => Lex.roundToX87 (fc 1 4932 false)) 0x7FFED72CB2A95C7EF6CD,
    eq "lit: tox87 1e5000" (fun _ => Lex.roundToX87 (fc 1 5000 false)) 0x7FFF8000000000000000,
    eq "lit: tox87 LDBL_MAX" (fun _ => Lex.roundToX87 (fc 18446744073709551615 16320 true)) 0x7FFEFFFFFFFFFFFFFFFF,
    eq "lit: tox87 2^16384" (fun _ => Lex.roundToX87 (fc 1 16384 true)) 0x7FFF8000000000000000,
    eq "lit: tox87 2^-16382" (fun _ => Lex.roundToX87 (fc 1 (-16382) true)) 0x00018000000000000000,
    eq "lit: tox87 2^-16445" (fun _ => Lex.roundToX87 (fc 1 (-16445) true)) 0x00000000000000000001,
    eq "lit: tox87 2^-16446" (fun _ => Lex.roundToX87 (fc 1 (-16446) true)) 0x00000000000000000000,
    eq "lit: tox87 1.5ulp" (fun _ => Lex.roundToX87 (fc 3 (-16446) true)) 0x00000000000000000002,
    eq "lit: tox87 2^-16447" (fun _ => Lex.roundToX87 (fc 1 (-16447) true)) 0x00000000000000000000,
    eq "lit: tox87 1e-4932" (fun _ => Lex.roundToX87 (fc 1 (-4932) false)) 0x0000261247C8F29357F0,
    eq "lit: tox87 1e-5000" (fun _ => Lex.roundToX87 (fc 1 (-5000) false)) 0x00000000000000000000,

    -- evalCharConst: escapes, prefixes, multi-char constants (GCC-compatible), UCNs.
    eq "lit: chr 'a'" (fun _ => chc "'a'") (some (Encoding.plain, 97)),
    eq "lit: chr 'Z'" (fun _ => chc "'Z'") (some (Encoding.plain, 90)),
    eq "lit: chr nul escape" (fun _ => chc "'\\0'") (some (Encoding.plain, 0)),
    eq "lit: chr newline escape" (fun _ => chc "'\\n'") (some (Encoding.plain, 10)),
    eq "lit: chr tab escape" (fun _ => chc "'\\t'") (some (Encoding.plain, 9)),
    eq "lit: chr cr escape" (fun _ => chc "'\\r'") (some (Encoding.plain, 13)),
    eq "lit: chr alert escape" (fun _ => chc "'\\a'") (some (Encoding.plain, 7)),
    eq "lit: chr backspace escape" (fun _ => chc "'\\b'") (some (Encoding.plain, 8)),
    eq "lit: chr formfeed escape" (fun _ => chc "'\\f'") (some (Encoding.plain, 12)),
    eq "lit: chr vtab escape" (fun _ => chc "'\\v'") (some (Encoding.plain, 11)),
    eq "lit: chr quote escape" (fun _ => chc "'\\''") (some (Encoding.plain, 39)),
    eq "lit: chr dquote escape" (fun _ => chc "'\\\"'") (some (Encoding.plain, 34)),
    eq "lit: chr question escape" (fun _ => chc "'\\?'") (some (Encoding.plain, 63)),
    eq "lit: chr backslash escape" (fun _ => chc "'\\\\'") (some (Encoding.plain, 92)),
    eq "lit: chr hex escape" (fun _ => chc "'\\x41'") (some (Encoding.plain, 65)),
    eq "lit: chr hex 7F" (fun _ => chc "'\\x7F'") (some (Encoding.plain, 127)),
    eq "lit: chr hex 80 signed" (fun _ => chc "'\\x80'") (some (Encoding.plain, -128)),
    eq "lit: chr hex FF signed" (fun _ => chc "'\\xFF'") (some (Encoding.plain, -1)),
    eq "lit: chr octal one digit" (fun _ => chc "'\\7'") (some (Encoding.plain, 7)),
    eq "lit: chr octal two digits" (fun _ => chc "'\\12'") (some (Encoding.plain, 10)),
    eq "lit: chr octal three digits" (fun _ => chc "'\\101'") (some (Encoding.plain, 65)),
    eq "lit: chr octal 377 signed" (fun _ => chc "'\\377'") (some (Encoding.plain, -1)),
    eq "lit: chr multichar two" (fun _ => chc "'ab'") (some (Encoding.plain, 0x6162)),
    eq "lit: chr multichar three" (fun _ => chc "'abc'") (some (Encoding.plain, 0x616263)),
    eq "lit: chr multichar four" (fun _ => chc "'abcd'") (some (Encoding.plain, 0x61626364)),
    eq "lit: chr u8 prefix" (fun _ => chc "u8'a'") (some (Encoding.utf8, 97)),
    eq "lit: chr u8 escape" (fun _ => chc "u8'\\n'") (some (Encoding.utf8, 10)),
    eq "lit: chr u16" (fun _ => chc "u'a'") (some (Encoding.utf16, 97)),
    eq "lit: chr u16 UCN" (fun _ => chc "u'\\u00e9'") (some (Encoding.utf16, 233)),
    eq "lit: chr u32" (fun _ => chc "U'a'") (some (Encoding.utf32, 97)),
    eq "lit: chr u32 UCN" (fun _ => chc "U'\\u00e9'") (some (Encoding.utf32, 233)),
    eq "lit: chr u32 astral UCN" (fun _ => chc "U'\\U0001F600'") (some (Encoding.utf32, 128512)),
    eq "lit: chr u32 max UCN" (fun _ => chc "U'\\U0010FFFF'") (some (Encoding.utf32, 1114111)),
    eq "lit: chr wide" (fun _ => chc "L'a'") (some (Encoding.wide, 97)),
    eq "lit: chr wide UCN" (fun _ => chc "L'\\u00e9'") (some (Encoding.wide, 233)),
    eq "lit: chr wide astral UCN" (fun _ => chc "L'\\U0001F600'") (some (Encoding.wide, 128512)),
    eq "lit: chr reject empty" (fun _ => chc "''") none,
    eq "lit: chr reject hex no digits" (fun _ => chc "'\\x'") none,
    eq "lit: chr reject short UCN" (fun _ => chc "'\\u12'") none,
    eq "lit: chr reject UCN above max" (fun _ => chc "'\\U00110000'") none,
    eq "lit: chr reject surrogate" (fun _ => chc "'\\uD800'") none,
    eq "lit: chr reject surrogate low" (fun _ => chc "'\\uDFFF'") none,
    eq "lit: chr reject u16 overflow" (fun _ => chc "u'\\U0001F600'") none,

    -- evalStringLit: plain strings are UTF-8 byte sequences.
    eq "lit: str plain abc" (fun _ => ssc "\"abc\"") (some (Encoding.plain, [97, 98, 99])),
    eq "lit: str plain empty" (fun _ => ssc "\"\"") (some (Encoding.plain, [])),
    eq "lit: str plain space" (fun _ => ssc "\"a b\"") (some (Encoding.plain, [97, 32, 98])),
    eq "lit: str escapes" (fun _ => ssc "\"\\t\\n\"") (some (Encoding.plain, [9, 10])),
    eq "lit: str nul escape" (fun _ => ssc "\"\\0\"") (some (Encoding.plain, [0])),
    eq "lit: str embedded nul" (fun _ => ssc "\"a\\0b\"") (some (Encoding.plain, [97, 0, 98])),
    eq "lit: str hex escapes" (fun _ => ssc "\"\\x41\\x42\"") (some (Encoding.plain, [65, 66])),
    eq "lit: str octal escapes" (fun _ => ssc "\"\\101\\102\"") (some (Encoding.plain, [65, 66])),
    eq "lit: str hex FF byte" (fun _ => ssc "\"\\xFF\"") (some (Encoding.plain, [255])),
    eq "lit: str utf8 source char" (fun _ => ssc "\"é\"") (some (Encoding.plain, [195, 169])),
    eq "lit: str UCN" (fun _ => ssc "\"\\u00e9\"") (some (Encoding.plain, [195, 169])),
    eq "lit: str astral UCN" (fun _ => ssc "\"\\U0001F600\"") (some (Encoding.plain, [240, 159, 152, 128])),
    eq "lit: str u8 prefix" (fun _ => ssc "u8\"abc\"") (some (Encoding.utf8, [97, 98, 99])),
    eq "lit: str u8 utf8 char" (fun _ => ssc "u8\"é\"") (some (Encoding.utf8, [195, 169])),
    eq "lit: str u8 astral" (fun _ => ssc "u8\"\\U0001F600\"") (some (Encoding.utf8, [240, 159, 152, 128])),
    eq "lit: str u16 bmp" (fun _ => ssc "u\"é\"") (some (Encoding.utf16, [233])),
    eq "lit: str u16 surrogate pair" (fun _ => ssc "u\"\\U0001F600\"") (some (Encoding.utf16, [55357, 56832])),
    eq "lit: str u32 bmp" (fun _ => ssc "U\"é\"") (some (Encoding.utf32, [233])),
    eq "lit: str u32 astral" (fun _ => ssc "U\"\\U0001F600\"") (some (Encoding.utf32, [128512])),
    eq "lit: str wide" (fun _ => ssc "L\"abc\"") (some (Encoding.wide, [97, 98, 99])),
    eq "lit: str wide astral" (fun _ => ssc "L\"\\U0001F600\"") (some (Encoding.wide, [128512])),
    eq "lit: str reject UCN above max" (fun _ => ssc "\"\\U00110000\"") none,
    eq "lit: str reject surrogate" (fun _ => ssc "\"\\uD800\"") none,
    eq "lit: str reject surrogate u8" (fun _ => ssc "u8\"\\uD800\"") none,
    eq "lit: str reject surrogate u16" (fun _ => ssc "u\"\\uD800\"") none,

    -- convertTokens (phases 5–7) on hand-built pp-tokens.
    eq "lit: tok keyword" (fun _ => convT #[pt .ident "int"]) [TokKind.kw Keyword.kwInt, TokKind.eof],
    eq "lit: tok identifier" (fun _ => convT #[pt .ident "foo"]) [TokKind.ident "foo", TokKind.eof],
    eq "lit: tok decimal int" (fun _ => convT #[pt .number "42"]) [TokKind.intLit 42 true false IntSize.none, TokKind.eof],
    eq "lit: tok hex int" (fun _ => convT #[pt .number "0x1F"]) [TokKind.intLit 31 false false IntSize.none, TokKind.eof],
    eq "lit: tok octal int" (fun _ => convT #[pt .number "017"]) [TokKind.intLit 15 false false IntSize.none, TokKind.eof],
    eq "lit: tok unsigned int" (fun _ => convT #[pt .number "42u"]) [TokKind.intLit 42 true true IntSize.none, TokKind.eof],
    eq "lit: tok decimal float" (fun _ => convT #[pt .number "1.5"]) [TokKind.floatLit ⟨15, -1, false⟩ FloatSuffix.none, TokKind.eof],
    eq "lit: tok float f suffix" (fun _ => convT #[pt .number "2.5f"]) [TokKind.floatLit ⟨25, -1, false⟩ FloatSuffix.f, TokKind.eof],
    eq "lit: tok hex float" (fun _ => convT #[pt .number "0x1.8p3"]) [TokKind.floatLit ⟨24, -1, true⟩ FloatSuffix.none, TokKind.eof],
    eq "lit: tok char const" (fun _ => convT #[pt .charConst "'a'"]) [TokKind.charLit Encoding.plain 97, TokKind.eof],
    eq "lit: tok wide char const" (fun _ => convT #[pt .charConst "L'a'"]) [TokKind.charLit Encoding.wide 97, TokKind.eof],
    eq "lit: tok string" (fun _ => convT #[pt .strLit "\"hi\""]) [TokKind.strLit Encoding.plain #[104, 105], TokKind.eof],
    eq "lit: tok punct assign" (fun _ => convT #[pt .punct "+="]) [TokKind.punct Punct.plusAssign, TokKind.eof],
    eq "lit: tok digraph" (fun _ => convT #[pt .punct "<:"]) [TokKind.punct Punct.lbracket, TokKind.eof],
    eq "lit: tok empty input" (fun _ => convT #[]) [TokKind.eof],
    eq "lit: tok reject stray" (fun _ => convT #[pt .other "@"]) [],
    eq "lit: tok reject header name" (fun _ => convT #[pt .headerName "<stdio.h>"]) [],

    -- Phase 6: adjacent string literals concatenate; a prefixed literal wins; mixing prefixes is an error.
    eq "lit: cat plain plain" (fun _ => cat2 "\"a\"" "\"b\"") (some (Encoding.plain, [97, 98])),
    eq "lit: cat three parts" (fun _ => cat3 "\"a\"" "\"b\"" "\"c\"") (some (Encoding.plain, [97, 98, 99])),
    eq "lit: cat u16 absorbs plain" (fun _ => cat2 "u\"a\"" "\"b\"") (some (Encoding.utf16, [97, 98])),
    eq "lit: cat u8 absorbs plain" (fun _ => cat2 "u8\"a\"" "\"b\"") (some (Encoding.utf8, [97, 98])),
    eq "lit: cat wide wide" (fun _ => cat2 "L\"a\"" "L\"b\"") (some (Encoding.wide, [97, 98])),
    eq "lit: cat plain then u16" (fun _ => cat2 "\"a\"" "u\"b\"") (some (Encoding.utf16, [97, 98])),
    eq "lit: cat reject u8 u16" (fun _ => cat2 "u8\"a\"" "u\"b\"") none
  ]

end Tests.Unit.Literal
