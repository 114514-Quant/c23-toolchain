/-
  Tests.Unit.Impl.W2_LIT — implementer-owned unit tests of task W2-LIT (group "impl-w2-lit").
  Edge cases beyond the locked "literal" vectors: radix/suffix corners, rounding ties and
  subnormal/overflow boundaries, character-constant and string-literal encoding corners,
  and phase-6 concatenation with prefix conversion.
-/
import C23
import C23.Lex.Literal.Decimal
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

/-- Bits and flag mask (1 inexact, 2 underflow, 4 overflow) of a decimal
    floating constant, or none when the token is not one / is malformed. -/
private def dfp (s : String) : Option (Nat × Nat) :=
  match C23.Lex.Literal.Decimal.lexDecFloat s with
  | some c => some (c.bits,
      (if c.inexact then 1 else 0) + (if c.underflow then 2 else 0) +
      (if c.overflow then 4 else 0))
  | none => none

/-- Classification of a token: none = not a decimal floating constant,
    some (9, 0, 0) = malformed, some (width, coeff, exp) = accepted. -/
private def dfpR (s : String) : Option (Nat × Nat × Int) :=
  match C23.Lex.Literal.Decimal.recognize s with
  | .notDec => none
  | .invalid => some (9, 0, 0)
  | .ok f c e => some (f.width, c, e)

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
,
    eq "dfp: 0_0df" (fun _ => dfp "0.0df") (some (838860800, 0)),
    eq "dfp: 1_0df" (fun _ => dfp "1.0df") (some (838860810, 0)),
    eq "dfp: 1_00df" (fun _ => dfp "1.00df") (some (830472292, 0)),
    eq "dfp: 1_000df" (fun _ => dfp "1.000df") (some (822084584, 0)),
    eq "dfp: 1_5df" (fun _ => dfp "1.5df") (some (838860815, 0)),
    eq "dfp: 2_5df" (fun _ => dfp "2.5df") (some (838860825, 0)),
    eq "dfp: 0_5df" (fun _ => dfp "0.5df") (some (838860805, 0)),
    eq "dfp: 7_5df" (fun _ => dfp "7.5df") (some (838860875, 0)),
    eq "dfp: 0_10df" (fun _ => dfp "0.10df") (some (830472202, 0)),
    eq "dfp: 100_0df" (fun _ => dfp "100.0df") (some (838861800, 0)),
    eq "dfp: 1em101df" (fun _ => dfp "1e-101df") (some (1, 0)),
    eq "dfp: 1em102df" (fun _ => dfp "1e-102df") (some (0, 3)),
    eq "dfp: 1em103df" (fun _ => dfp "1e-103df") (some (0, 3)),
    eq "dfp: 5em102df" (fun _ => dfp "5e-102df") (some (0, 3)),
    eq "dfp: 1e96df" (fun _ => dfp "1e96df") (some (1603224128, 0)),
    eq "dfp: 9_999999e96df" (fun _ => dfp "9.999999e96df") (some (2012780159, 0)),
    eq "dfp: 1e97df" (fun _ => dfp "1e97df") (some (2013265920, 5)),
    eq "dfp: 1_234567em90df" (fun _ => dfp "1.234567e-90df") (some (43177607, 0)),
    eq "dfp: 1234567em3df" (fun _ => dfp "1234567e-3df") (some (823318151, 0)),
    eq "dfp: 1234568e1df" (fun _ => dfp "1234568e1df") (some (856872584, 0)),
    eq "dfp: 9999999e90df" (fun _ => dfp "9999999e90df") (some (2012780159, 0)),
    eq "dfp: 1e6df" (fun _ => dfp "1e6df") (some (897581057, 0)),
    eq "dfp: 1em96df" (fun _ => dfp "1e-96df") (some (41943041, 0)),
    eq "dfp: 1em95df" (fun _ => dfp "1e-95df") (some (50331649, 0)),
    eq "dfp: 1000_0df" (fun _ => dfp "1'000.0df") (some (838870800, 0)),
    eq "dfp: 12345_6df" (fun _ => dfp "12'345.6df") (some (838984256, 0)),
    eq "dfp: 0_0dd" (fun _ => dfp "0.0dd") (some (3575858104132173824, 0)),
    eq "dfp: 1_0dd" (fun _ => dfp "1.0dd") (some (3575858104132173834, 0)),
    eq "dfp: 1_00dd" (fun _ => dfp "1.00dd") (some (3566850904877432932, 0)),
    eq "dfp: 1em398dd" (fun _ => dfp "1e-398dd") (some (1, 0)),
    eq "dfp: 1em399dd" (fun _ => dfp "1e-399dd") (some (0, 3)),
    eq "dfp: 1e384dd" (fun _ => dfp "1e384dd") (some (6909521828386340864, 0)),
    eq "dfp: 1e385dd" (fun _ => dfp "1e385dd") (some (8646911284551352320, 5)),
    eq "dfp: 9999999999999999e0dd" (fun _ => dfp "9999999999999999e0dd") (some (7814738154233069567, 0)),
    eq "dfp: 99999999999999999e0dd" (fun _ => dfp "99999999999999999e0dd") (some (3603879701896396800, 1)),
    eq "dfp: 9_999999999999999e384dd" (fun _ => dfp "9.999999999999999e384dd") (some (8645652285482926079, 0)),
    eq "dfp: 1_0000000000000002em390dd" (fun _ => dfp "1.0000000000000002e-390dd") (some (100000000, 3)),
    eq "dfp: 1234567890123456e1dd" (fun _ => dfp "1234567890123456e1dd") (some (3595107070531779264, 0)),
    eq "dfp: 1em300dd" (fun _ => dfp "1e-300dd") (some (882705526964617217, 0)),
    eq "dfp: 1e300dd" (fun _ => dfp "1e300dd") (some (6287025079809212417, 0)),
    eq "dfp: 5em399dd" (fun _ => dfp "5e-399dd") (some (0, 3)),
    eq "dfp: 0_0dl" (fun _ => dfp "0.0dl") (some (64124866202905121212351629665868185600, 0)),
    eq "dfp: 1_0dl" (fun _ => dfp "1.0dl") (some (64124866202905121212351629665868185610, 0)),
    eq "dfp: 1_00dl" (fun _ => dfp "1.00dl") (some (64114481609188051557094568673209745508, 0)),
    eq "dfp: 1_5dl" (fun _ => dfp "1.5dl") (some (64124866202905121212351629665868185615, 0)),
    eq "dfp: 1em6176dl" (fun _ => dfp "1e-6176dl") (some (1, 0)),
    eq "dfp: 1em6177dl" (fun _ => dfp "1e-6177dl") (some (0, 3)),
    eq "dfp: 1e6144dl" (fun _ => dfp "1e6144dl") (some (127596503001634854143508416794254639104, 0)),
    eq "dfp: 1e6145dl" (fun _ => dfp "1e6145dl") (some (159507359494189904748456847233641349120, 5)),
    eq "dfp: 9999999999999999999999999999999999e6111dl" (fun _ => dfp "9999999999999999999999999999999999e6111dl") (some (127605503001634854143508416794254639103, 0)),
    eq "dfp: 1234567890123456789012345678901234e0dl" (fun _ => dfp "1234567890123456789012345678901234e0dl") (some (64136485364512314324397703004205527026, 0)),
    -- recognition: mixed-case suffixes, pure integers, hex, junk
    eq "dfp: mixed case DF accepted" (fun _ => dfpR "1.0DF") (some (32, 10, -1)),
    eq "dfp: mixed case dF rejected" (fun _ => dfpR "1.0dF") (some (9, 0, 0)),
    eq "dfp: mixed case Dd rejected" (fun _ => dfpR "1.0Dd") (some (9, 0, 0)),
    eq "dfp: mixed case dL rejected" (fun _ => dfpR "1.0dL") (some (9, 0, 0)),
    eq "dfp: pure integer rejected" (fun _ => dfpR "42df") (some (9, 0, 0)),
    eq "dfp: hex body rejected" (fun _ => dfpR "0x1p3df") (some (9, 0, 0)),
    eq "dfp: float suffix not decimal" (fun _ => dfpR "1.0f") none,
    eq "dfp: plain decimal not decimal float" (fun _ => dfpR "1.5") none,
    eq "dfp: bad separator rejected" (fun _ => dfpR "1'.0df") (some (9, 0, 0)),
    eq "dfp: exponent form coeff/exp" (fun _ => dfpR "1.0e5df") (some (32, 10, 4)),
    eq "dfp: negative exponent" (fun _ => dfpR "1.0e-5df") (some (32, 10, -6)),
    eq "dfp: uppercase E" (fun _ => dfpR "1.0E5df") (some (32, 10, 4)),
    eq "dfp: leading dot" (fun _ => dfpR ".5df") (some (32, 5, -1)),
    eq "dfp: trailing dot" (fun _ => dfpR "5.df") (some (32, 5, 0)),
    eq "dfp: dd recognized" (fun _ => dfpR "1.0dd") (some (64, 10, -1)),
    eq "dfp: dl recognized" (fun _ => dfpR "1.0dl") (some (128, 10, -1)),
    eq "dfp: sign bit via negate" (fun _ => C23.Lex.Literal.Decimal.negate C23.Lex.Literal.Decimal.Fmt.df 838860810) 2986344458,
    -- GCC 13 measured: negate of 9999999999999999e0dd bits = -9999999999999999e0dd
    eq "dfp: negate large dd" (fun _ => C23.Lex.Literal.Decimal.negate C23.Lex.Literal.Decimal.Fmt.dd 7814738154233069567) 17038110191087845375
]

def group : Group := { name := "impl-w2-lit", cases := cases }

end Tests.Unit.Impl.W2_LIT
