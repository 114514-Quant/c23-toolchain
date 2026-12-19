/-
  Tests.Unit.Impl.W2_SINIT — implementer-owned unit tests of task W2-SINIT (group "impl-w2-sinit").
  Focused tests of `Sema.checkLocalInit` / `Sema.checkStaticInit` (C23/Sema/Init.lean):
  designators, brace elision, string literals, unknown-size array completion, and the
  exact static data (byte runs, zero runs, address relocations).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_SINIT
open C23 C23.Test C23.TAST C23.Sema

/-! ## Fixtures -/

private def H : SemaHooks := Sema.mkHooks 20

private def qInt (k : IntKind) : QType := QType.mk (.int k) {}
private def qI : QType := qInt .int
private def qC : QType := qInt .char
private def qPtr : QType := QType.mk (.pointer qI) {}
private def qArr (e : QType) (n : Nat) : QType := QType.mk (.array e (.known n)) {}
private def qArrU (e : QType) : QType := QType.mk (.array e .unknown) {}
/-- `struct __va_list_tag { unsigned gp_offset; unsigned fp_offset;
    void *overflow_arg_area; void *reg_save_area; }` — tag 0, 24 bytes. -/
private def qS : QType := QType.mk (.struct vaListTagId) {}

private def lit (n : Nat) : AST.Expr := .intLit n true false .none {}
private def eI (n : Nat) : AST.Initializer := .expr (lit n)
private def br (xs : List AST.Initializer) : AST.Initializer :=
  .list (xs.map (fun x => ([], x))) {}
private def brD (xs : List (List AST.Designator × AST.Initializer)) : AST.Initializer :=
  .list xs {}
private def strI (units : Array Nat) : AST.Initializer := .expr (.strLit .plain units {})

/-! ## Local initializers -/

private def liOk (ty : QType) (ini : AST.Initializer) : Bool :=
  match (checkLocalInit H ty ini).run {} with
  | .ok _ => true
  | .error _ => false

private def liErr (ty : QType) (ini : AST.Initializer) : Bool :=
  match (checkLocalInit H ty ini).run {} with
  | .ok _ => false
  | .error _ => true

private def liZero (ty : QType) (ini : AST.Initializer) : Bool :=
  match (checkLocalInit H ty ini).run {} with
  | .ok ((_, .mk zf _), _) => zf
  | .error _ => false

private def liOffsets (ty : QType) (ini : AST.Initializer) : Option (List Nat) :=
  match (checkLocalInit H ty ini).run {} with
  | .ok ((_, .mk _ its), _) =>
    some (its.map (fun it =>
      match it with
      | .store off _ _ => off
      | .string off _ _ _ => off))
  | .error _ => none

private def liTy (ty : QType) (ini : AST.Initializer) : Option CType :=
  match (checkLocalInit H ty ini).run {} with
  | .ok ((t, _), _) => some t.ty
  | .error _ => none

/-! ## Static initializers -/

private def siData (h : SemaHooks) (ty : QType) (ini : AST.Initializer) :
    Option (List DataItem) :=
  match (checkStaticInit h ty ini).run {} with
  | .ok ((_, ds), _) => some ds
  | .error _ => none

private def siErr (ty : QType) (ini : AST.Initializer) : Bool :=
  match (checkStaticInit H ty ini).run {} with
  | .ok _ => false
  | .error _ => true

/-- Hooks whose `rvalue` maps `&g` to the address of a global object `g` of type `int`. -/
private def addrHooks : SemaHooks :=
  { H with rvalue := fun e =>
      match e with
      | .unary .addrOf (.ident "g" _) _ =>
        pure (mkExpr (.addrOf (mkExpr (.var (.global "g")) qI {})) qPtr {})
      | _ => H.rvalue e }

/-! ## Cases -/

def cases : List Case := [
  -- scalars (§6.7.10 p9–11)
  eq "sinit: local scalar" (fun _ => liOffsets qI (eI 5)) (some [0]),
  eq "sinit: local scalar covers object" (fun _ => liZero qI (eI 5)) false,
  eq "sinit: local scalar braced" (fun _ => liOffsets qI (br [eI 7])) (some [0]),
  eq "sinit: local scalar excess braced rejected" (fun _ => liErr qI (br [eI 1, eI 2])) true,
  -- arrays
  eq "sinit: array full" (fun _ => liOffsets (qArr qI 3) (br [eI 1, eI 2, eI 3]))
    (some [0, 4, 8]),
  eq "sinit: array full covers object"
    (fun _ => liZero (qArr qI 3) (br [eI 1, eI 2, eI 3])) false,
  eq "sinit: array partial zero-fills" (fun _ => liZero (qArr qI 4) (br [eI 1])) true,
  eq "sinit: array of unknown size completed"
    (fun _ => liTy (qArrU qI) (br [eI 1, eI 2, eI 3])) (some (.array qI (.known 3))),
  eq "sinit: array designator"
    (fun _ => liOffsets (qArr qI 4) (brD [([.index (lit 2)], eI 5)])) (some [8]),
  eq "sinit: array designator zero-fills"
    (fun _ => liZero (qArr qI 4) (brD [([.index (lit 2)], eI 5)])) true,
  eq "sinit: array excess rejected" (fun _ => liErr (qArr qI 2) (br [eI 1, eI 2, eI 3])) true,
  -- string literals (§6.7.10 p17–19)
  eq "sinit: string exact" (fun _ => liZero (qArr qC 4) (strI #[97, 98, 99])) false,
  eq "sinit: string completes unknown size"
    (fun _ => liTy (qArrU qC) (strI #[97, 98])) (some (.array qC (.known 3))),
  eq "sinit: string shorter than array zero-fills"
    (fun _ => liZero (qArr qC 6) (strI #[97, 98])) true,
  eq "sinit: string too long rejected"
    (fun _ => liErr (qArr qC 3) (strI #[97, 98, 99, 100])) true,
  eq "sinit: braced string" (fun _ => liOk (qArr qC 4) (br [strI #[97, 98, 99]])) true,
  -- nested aggregates and brace elision
  eq "sinit: 2D nested"
    (fun _ => liOffsets (qArr (qArr qI 2) 2) (br [br [eI 1, eI 2], br [eI 3, eI 4]]))
    (some [0, 4, 8, 12]),
  eq "sinit: 2D flat brace elision"
    (fun _ => liOffsets (qArr (qArr qI 2) 2) (br [eI 1, eI 2, eI 3, eI 4]))
    (some [0, 4, 8, 12]),
  -- records
  eq "sinit: struct sequential" (fun _ => liOffsets qS (br [eI 1, eI 2])) (some [0, 4]),
  eq "sinit: struct designator"
    (fun _ => liOffsets qS (brD [([.field "fp_offset"], eI 9)])) (some [4]),
  eq "sinit: struct designator zero-fills"
    (fun _ => liZero qS (brD [([.field "fp_offset"], eI 9)])) true,
  eq "sinit: struct excess rejected"
    (fun _ => liErr qS (br [eI 1, eI 2, eI 3, eI 4, eI 5])) true,
  -- static data
  eq "sinit: static int bytes" (fun _ => siData H qI (eI 5)) (some [.bytes #[5, 0, 0, 0]]),
  eq "sinit: static array bytes"
    (fun _ => siData H (qArr qI 3) (br [eI 1, eI 2, eI 3]))
    (some [.bytes #[1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0]]),
  eq "sinit: static partial array"
    (fun _ => siData H (qArr qI 4) (br [eI 1]))
    (some [.bytes (#[1, 0, 0, 0] ++ (List.replicate 12 (0 : UInt8)).toArray)]),
  eq "sinit: static string bytes"
    (fun _ => siData H (qArr qC 6) (strI #[97, 98])) (some [.bytes #[97, 98, 0, 0, 0, 0]]),
  eq "sinit: static null pointer" (fun _ => siData H qPtr (eI 0)) (some [.zero 8]),
  eq "sinit: static address constant"
    (fun _ => siData addrHooks qPtr (.expr (.unary .addrOf (.ident "g" {}) {})))
    (some [.addr "g" 0 8]),
  eq "sinit: static excess rejected"
    (fun _ => siErr (qArr qI 2) (br [eI 1, eI 2, eI 3])) true
]

def group : Group := { name := "impl-w2-sinit", cases := cases }

end Tests.Unit.Impl.W2_SINIT
