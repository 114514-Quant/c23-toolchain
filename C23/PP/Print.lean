/-
  C23.PP.Print — LOCKED (Leader-owned): `-E` output of preprocessing tokens.
  One output line per logical line (`bol`), a single space where `spaceBefore` is set.
  Tests compare `-E` output after normalisation (scripts/run_tests.py collapses white space and drops
  blank lines and `#` line markers), so exact spacing beyond token separation does not matter.
-/
import C23.Core.Token

namespace C23.PP

/-- Would printing `a` immediately followed by `b` risk forming a different token? -/
def needsSeparator (a b : PPToken) : Bool :=
  let word (k : PPKind) := k == .ident || k == .number
  (word a.kind && word b.kind) || (a.kind == .punct && b.kind == .punct) ||
  (a.kind == .number && b.kind == .punct && (b.text == "." || b.text == "+" || b.text == "-"))

def printTokens (toks : Array PPToken) : String := Id.run do
  let mut out := ""
  let mut prev : Option PPToken := none
  for t in toks do
    match prev with
    | none => pure ()
    | some p =>
      if t.bol then out := out ++ "\n"
      else if t.spaceBefore || needsSeparator p t then out := out ++ " "
    out := out ++ t.text
    prev := some t
  return out ++ "\n"

end C23.PP
