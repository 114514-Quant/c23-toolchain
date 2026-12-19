/-
  Tests.Unit.Impl.W2_LIT — implementer-owned unit tests of task W2-LIT (group "impl-w2-lit").
  Edge cases beyond the locked "literal" vectors: radix/suffix corners, rounding ties and
  subnormal/overflow boundaries, character-constant and string-literal encoding corners,
  and phase-6 concatenation with prefix conversion.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_LIT
open C23 C23.Test

private def pint (s : String) : Option (Nat × Bool × Bool × IntSize) := Lex.parseIntLiteral s
private def pflt (s : String) : Option (FloatConst × FloatSuffix) := Lex.parseFloatLiteral s
private def fc (mant : Nat) (e : Int) (b2 : Bool) : FloatConst := { mant := mant, exp := e, base2 := b2 }
private def chc (s : String) : Option (Encoding × Int) := (Lex.evalCharConst {} s).toOption
/-- Code units of a string literal spelling (with prefix and quotes); [] if rejected. -/
private def ssc (s : String) : List Nat :=
  match Lex.evalStringLit {} s with
  | .ok p => p.2.toList
  | .error _ => []
private def cat2 (a b : String) : Option (Encoding × List Nat) :=
  match Lex.convertTokens #[{ kind := .strLit, text := a }, { kind := .strLit, text := b }] with
  | .ok a => match a.toList with
    | { kind := .strLit e us, .. } :: _ => some (e, us.toList)
    | _ => none
  | .error _ => none

/-- Messages of the dialect diagnostics of `convertTokensDiag` (PH2-STD-LEX). -/
private def c11o (ped : Bool) : LangOpts := { std := .c11, warn := { pedantic := ped } }
private def c23o : LangOpts := { std := .c23 }
private def ppt (k : PPKind) (t : String) : PPToken := { kind := k, text := t }
private def diagsOf (o : LangOpts) (ts : List PPToken) : List String :=
  match Lex.convertTokensDiag ts.toArray o with
  | .ok (_, ds) => ds.toList.map (·.msg)
  | .error d => ["ERROR: " ++ d.msg]

private def cases : List Case := [
    -- integer constants: radix and separator corners
    eq "int octal zero with u" (fun _ => pint "0u") (some (0, false, true, IntSize.none)),
    eq "int octal llong" (fun _ => pint "0777ll") (some (511, false, false, IntSize.llong)),
    eq "int hex upper X" (fun _ => pint "0X1F") (some (31, false, false, IntSize.none)),
    eq "int binary zero" (fun _ => pint "0b0") (some (0, false, false, IntSize.none)),
    eq "int sep after prefix rejected" (fun _ => pint "0x'1") none,
    eq "int sep trailing rejected" (fun _ => pint "0x1'") none,
    eq "int mixed case wb rejected" (fun _ => pint "42wB") none,
    eq "int mixed case ll rejected" (fun _ => pint "42lL") none,
    eq "int wb then U accepted" (fun _ => pint "42wbU") (some (42, true, true, IntSize.bitInt)),
    -- floating constants: radix and suffix corners
    eq "float sep in int part" (fun _ => pflt "1'000e5") (some ({ mant := 1000, exp := 5, base2 := false }, .none)),
    eq "float neg hex exp" (fun _ => pflt "0x1p-2") (some ({ mant := 1, exp := -2, base2 := true }, .none)),
    eq "float neg dec exponent" (fun _ => pflt "1.5E-2") (some ({ mant := 15, exp := -3, base2 := false }, .none)),
    eq "float f after dot only" (fun _ => pflt "1.f") (some ({ mant := 1, exp := 0, base2 := false }, .f)),
    eq "float exp then f suffix" (fun _ => pflt "1e5f") (some ({ mant := 1, exp := 5, base2 := false }, .f)),
    eq "float lone suffix rejected" (fun _ => pflt "f") none,
    eq "float hex frac no p rejected" (fun _ => pflt "0x1.5") none,
    eq "float double dot rejected" (fun _ => pflt "1..5") none,
    eq "float double exp rejected" (fun _ => pflt "1.5e2e3") none,
    -- rounding
    eq "round double 1.0" (fun _ => Lex.roundToDouble (fc 1 0 false)) 0x3FF0000000000000,
    eq "round double 3.0" (fun _ => Lex.roundToDouble (fc 3 0 false)) 0x4008000000000000,
    eq "round double 5 subnormal ulp" (fun _ => Lex.roundToDouble (fc 5 (-1074) true)) 0x0000000000000005,
    eq "round double 2^54 tie" (fun _ => Lex.roundToDouble (fc 9007199254740993 1 true)) 0x4350000000000000,
    eq "round double 1.0 float" (fun _ => Lex.roundToFloat (fc 1 0 false)) 0x3F800000,
    eq "round float min normal" (fun _ => Lex.roundToFloat (fc 1 (-126) true)) 0x00800000,
    eq "round float overflow" (fun _ => Lex.roundToFloat (fc 1 129 true)) 0x7F800000,
    eq "round x87 1.0" (fun _ => Lex.roundToX87 (fc 1 0 false)) 0x3FFF8000000000000000,
    eq "round x87 1.5 ulp tie" (fun _ => Lex.roundToX87 (fc 3 (-16382) true)) 0x0002C000000000000000,
    -- character constants: escapes, prefixes, ranges
    eq "char escaped quote" (fun _ => chc "'\\''") (some (Encoding.plain, 39)),
    eq "char multichar escapes" (fun _ => chc "'\\x41\\x42'") (some (Encoding.plain, 0x4142)),
    eq "char u8 hex byte" (fun _ => chc "u8'\\xFF'") (some (Encoding.utf8, 255)),
    eq "char u16 max" (fun _ => chc "u'\\xFFFF'") (some (Encoding.utf16, 65535)),
    eq "char u16 overflow rejected" (fun _ => chc "u'\\x10000'") none,
    eq "char U32 CJK" (fun _ => chc "U'\\u4E2D'") (some (Encoding.utf32, 0x4E2D)),
    eq "char wide CJK" (fun _ => chc "L'\\u4E2D'") (some (Encoding.wide, 0x4E2D)),
    eq "char no closing quote rejected" (fun _ => chc "'a") none,
    eq "char prefix multichar rejected" (fun _ => chc "u8'ab'") none,
    -- string literals: escapes, prefixes, UCN encoding
    eq "str hex then UCN" (fun _ => ssc "\"\\x41\\u00e9\"") [65, 195, 169],
    eq "str octal FF" (fun _ => ssc "\"\\377\"") [255],
    eq "str u8 hex byte" (fun _ => ssc "u8\"\\xFF\"") [255],
    eq "str u16 hex unit" (fun _ => ssc "u\"\\x41\"") [65],
    eq "str wide newline" (fun _ => ssc "L\"\\n\"") [10],
    eq "str u16 astral UCN" (fun _ => ssc "u\"\\U0001F600\"") [55357, 56832],
    eq "str reject u16 astral UCN" (fun _ => ssc "u\"\\U00110000\"") [],
    -- phase 6: concatenation with prefix conversion
    eq "cat u8 absorbs plain" (fun _ => cat2 "u8\"a\"" "\"b\"") (Encoding.utf8, [97, 98]),
    eq "cat wide absorbs plain" (fun _ => cat2 "L\"a\"" "\"b\"") (Encoding.wide, [97, 98]),
    eq "cat plain non-ascii into u16" (fun _ => cat2 "\"a\\u00e9\"" "u\"b\"") (Encoding.utf16, [97, 233, 98]),
    -- UCN rules (C23 6.4.3p2): below U+00A0 only $ @ ` are allowed
    eq "ucn dollar ok" (fun _ => chc "'\\u0024'") (some (Encoding.plain, 0x24)),
    eq "ucn at-sign ok" (fun _ => chc "'\\u0040'") (some (Encoding.plain, 0x40)),
    eq "ucn backtick ok" (fun _ => chc "'\\u0060'") (some (Encoding.plain, 0x60)),
    eq "ucn lowercase e rejected" (fun _ => chc "'\\u0065'") none,
    eq "ucn control rejected" (fun _ => chc "'\\u0009'") none,
    -- dialect-specific pedantic diagnostics of the lexer (PH2-STD-LEX)
    eq "c11 pedantic binary constant" (fun _ => diagsOf (c11o true) [ppt .number "0b1010"]) ["binary constants are a C23 feature or GCC extension"],
    eq "no pedantic without -pedantic" (fun _ => diagsOf (c11o false) [ppt .number "0b1010"]) ([] : List String),
    eq "pedantic wb suffix" (fun _ => diagsOf (c11o true) [ppt .number "42wb"]) ["ISO C does not support literal 'wb' suffixes before C23"],
    eq "pedantic uwb suffix" (fun _ => diagsOf (c11o true) [ppt .number "42uwb"]) ["ISO C does not support literal 'wb' suffixes before C23"],
    eq "no wb pedantic in c23" (fun _ => diagsOf c23o [ppt .number "42wb"]) ([] : List String)
]

def group : Group := { name := "impl-w2-lit", cases := cases }

end Tests.Unit.Impl.W2_LIT
