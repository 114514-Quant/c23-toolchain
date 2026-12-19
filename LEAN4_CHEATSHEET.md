# Lean 4.15 cheat sheet for this repository (LOCKED, Leader-owned)

No Mathlib. Core + `Std` only. `autoImplicit` is off: declare every variable.

## Syntax reminders
* `/-` inside a comment opens a NESTED comment — never write `++/--` or `a/-b` in comments.
* String interpolation: `s!"x = {x}"`; a literal `{` is written `\{`.
* Int division: `/` and `%` on `Int` are floor/Euclidean; C semantics need `Int.tdiv` / `Int.tmod`.
* `Nat` subtraction truncates at 0 (`3 - 5 = 0`).
* Structures with defaults: `{ name := "x" }`; update: `{ s with pos := s.pos + 1 }`.
* `deriving DecidableEq` does NOT work for nested inductives (`AST.Expr`, `CType`, ...); use `==` (BEq).
* Functions over nested inductives (`List Expr` inside `Expr`) need `partial def` (allowed outside
  `_no_partial` files) or explicit mutual recursion.
* Dot notation `x.foo` resolves in the namespace of `x`'s type: to add `foo` to `C23.X86.Instr` from
  another namespace write `def _root_.C23.X86.Instr.foo ...`.
* Arrays: `a[i]!` (panics if out of range), `a[i]?` (Option), `a.getD i d`, `a.push x`, `a.set! i x`,
  `a.modify i f`, `a.size`, `a.toList`, `List.toArray`. `Array.mkArray n x`.
* Hash maps: `import Std.Data.HashMap`; `Std.HashMap String Nat`; `.insert k v`, `.get? k`, `.contains k`.
* Monads: `StateT S (Except Diag)`; `throw { loc := l, msg := "..." }`; `get`, `set`, `modify`.
  `for x in xs do ...` with `let mut` inside `do`.
* Bytes: `UInt8.ofNat n`, `b.toNat`, `ByteArray` ↔ `Array UInt8` via `⟨arr⟩` / `.data`.
* `BitVec w`: `BitVec.ofNat w n`, `BitVec.ofInt w i`, `.toNat`, `.toInt`, `x + y`, `x * y`, `x &&& y`,
  `x ||| y`, `x ^^^ y`, `x <<< k`, `x >>> k`, `x.sshiftRight k`, `x.sdiv y`, `x.srem y`, `x / y`, `x % y`.

## Proof tactics that work without Mathlib
* `decide` — finite, decidable goals (small!). `rfl` — definitional equality.
* `omega` — linear arithmetic over `Nat`/`Int`, including `/` and `%` by numerals.
* `simp [f, g]` — unfold definitions `f`, `g` and simplify; `simp only [...]`; `simp_all`.
* `cases x <;> simp [f]` — case split on an enum then close every case.
* `induction xs with | nil => ... | cons x xs ih => ...`.
* `split` — split `if`/`match` in the goal; `by_cases h : p`.
* `bv_decide` (`import Std.Tactic.BVDecide`) — goals about fixed-width `BitVec` (e.g.
  `∀ x : BitVec 32, x * 8 = x <<< 3`). Its axiom `Lean.ofReduceBool` is accepted.
* `exact?`/`apply?` are not available offline reliably; search core lemmas with
  `#check @List.length_append` style guesses and `#print` in a scratch file.
* Write the obligation proof in a scratch file first: `lake env lean scratch.lean`.

## Common build errors
* `unknown identifier` → missing `import` or namespace (`open C23`).
* `failed to synthesize Inhabited` → `partial def` needs `Inhabited` of the result type.
* `fail to show termination` → use `partial def` (if allowed) or add a fuel parameter.
* `typeclass instance problem is stuck` → add a type ascription, e.g. `(i : Nat)`.
