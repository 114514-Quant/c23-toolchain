/-
  Tests.Unit.Impl.W2_AR — implementer-owned unit tests of task W2-AR (group "impl-w2-ar").
  Writer layout (deterministic header, GNU short/long names, symbol index, padding) and
  reader rejection paths.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_AR
open C23
open C23.Test

def str (s : String) : Array UInt8 := (s.toList.map (fun c => UInt8.ofNat c.toNat)).toArray
def pad (s : String) (n : Nat) : String := s ++ String.mk (List.replicate (n - s.length) ' ')

def bl (a : Array UInt8) : List Nat := a.toList.map (fun b => b.toNat)

def bytes (b : ByteArray) : List Nat := bl b.data

/-- Members rendered as (name, byte list) pairs; `none` when the read failed. -/
def mems (r : CResult (Array (String × ByteArray))) : Option (Array (String × List Nat)) :=
  match r with
  | .ok a => some (a.map (fun m => (m.1, m.2.data.toList.map (fun b => b.toNat))))
  | .error _ => none

/-- True when the read failed. -/
def errOf (r : CResult (Array (String × ByteArray))) : Bool :=
  match r with | .error _ => true | .ok _ => false

def one : ByteArray := Link.writeArchive #[("a.o", ⟨str "hi"⟩)] #[]

def cases : List Case := [
  eq "one-member layout"
    (fun _ => bytes one)
    (bl (str ("!<arch>\n" ++ pad "a.o/" 16 ++ pad "0" 12 ++ pad "0" 6 ++ pad "0" 6 ++ pad "0" 8
      ++ pad "2" 10 ++ "`\n" ++ "hi"))),
  eq "empty archive is the magic"
    (fun _ => bytes (Link.writeArchive #[] #[])) (bl (str "!<arch>\n")),
  eq "pad size"
    (fun _ => (Link.writeArchive #[("a.o", ⟨str "abc"⟩)] #[]).size) (8 + 60 + 4),
  eq "pad byte"
    (fun _ => (bytes (Link.writeArchive #[("a.o", ⟨str "abc"⟩)] #[]))[71]?) (some 0x0a),
  eq "roundtrip several members"
    (fun _ => mems (Link.readArchive (Link.writeArchive
      #[("a.o", ⟨str "ab"⟩), ("b.o", ⟨str "xyzw"⟩), ("c.o", ⟨str "z"⟩)] #[])))
    (some #[("a.o", [97, 98]), ("b.o", [120, 121, 122, 119]), ("c.o", [122])]),
  eq "roundtrip long name"
    (fun _ => mems (Link.readArchive (Link.writeArchive #[("very_long_member_name.o", ⟨str "hi"⟩)] #[])))
    (some #[("very_long_member_name.o", [104, 105])]),
  eq "roundtrip two long names"
    (fun _ => mems (Link.readArchive (Link.writeArchive
      #[("very_long_first_name.o", ⟨str "hi"⟩), ("another_extremely_long.o", ⟨str "yo"⟩)] #[])))
    (some #[("very_long_first_name.o", [104, 105]), ("another_extremely_long.o", [121, 111])]),
  eq "roundtrip binary data"
    (fun _ => mems (Link.readArchive (Link.writeArchive #[("x.o", ⟨#[0x00, 0xff, 0x10, 0x7f]⟩)] #[])))
    (some #[("x.o", [0, 255, 16, 127])]),
  eq "symbol index skipped"
    (fun _ => mems (Link.readArchive (Link.writeArchive #[("b.o", ⟨str "xy"⟩)] #[("foo", 0)])))
    (some #[("b.o", [120, 121])]),
  eq "symbol table bytes"
    (fun _ => (bytes (Link.writeArchive #[("b.o", ⟨str "xy"⟩)] #[("foo", 0)])).drop 68 |>.take 12)
    [0, 0, 0, 1, 0, 0, 0, 80, 0x66, 0x6f, 0x6f, 0],
  eq "rejects bad magic" (fun _ => errOf (Link.readArchive ⟨str "x<arch>\n"⟩)) true,
  eq "rejects truncated header"
    (fun _ => errOf (Link.readArchive ⟨str "!<arch>\n" ++ str (pad "a.o/" 16)⟩)) true,
  eq "rejects truncated data"
    (fun _ => errOf (Link.readArchive
      ⟨str ("!<arch>\n" ++ pad "a.o/" 16 ++ pad "0" 12 ++ pad "0" 6 ++ pad "0" 6 ++ pad "0" 8
        ++ pad "100" 10 ++ "`\n" ++ "abc")⟩)) true,
  eq "rejects bad fmag"
    (fun _ => errOf (Link.readArchive
      ⟨str ("!<arch>\n" ++ pad "a.o/" 16 ++ pad "0" 12 ++ pad "0" 6 ++ pad "0" 6 ++ pad "0" 8
        ++ pad "2" 10 ++ "xx" ++ "hi")⟩)) true,
  eq "rejects out-of-range long-name offset"
    (fun _ => errOf (Link.readArchive
      ⟨str ("!<arch>\n" ++ pad "//" 16 ++ pad "0" 12 ++ pad "0" 6 ++ pad "0" 6 ++ pad "0" 8
        ++ pad "4" 10 ++ "`\n" ++ "abc\n" ++ pad "/99" 16 ++ pad "0" 12 ++ pad "0" 6
        ++ pad "0" 6 ++ pad "0" 8 ++ pad "2" 10 ++ "`\n" ++ "hi")⟩)) true,
  eq "empty archive reads back empty"
    (fun _ => mems (Link.readArchive ⟨str "!<arch>\n"⟩)) (some #[]),
]

def group : Group := { name := "impl-w2-ar", cases := cases }

end Tests.Unit.Impl.W2_AR
