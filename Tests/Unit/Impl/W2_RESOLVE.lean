/-
  Tests.Unit.Impl.W2_RESOLVE — implementer-owned unit tests of task W2-RESOLVE (group "impl-w2-resolve").
  Focused cases of selectObjects: strong/weak symbol table, duplicate-definition errors,
  archive member extraction (including the re-scan pass) and undefined-reference errors.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_RESOLVE
open C23 C23.Test

def group : Group := { name := "impl-w2-resolve", cases := cases }
where
  /-- Symbol with given name, section (`none` = undefined reference) and bind. -/
  sym (n : String) (sec : Option Nat) (b : Obj.SymBind := .global) : Obj.Symbol :=
    { name := n, sec := sec, bind := b }
  /-- Object with one `.text` section and the given symbols. -/
  obj (name : String) (syms : List Obj.Symbol) : Obj.ObjFile :=
    { name := name,
      sections := #[{ name := ".text", exec := true, data := #[0xc3], size := 1 }],
      symbols := syms.toArray }
  lib (name : String) (ms : List Obj.ObjFile) : Link.Archive :=
    { name := name, members := ms.toArray }
  /-- `some names` on success (in selection order), `none` on error. -/
  names (r : CResult (Array Obj.ObjFile)) : Option (Array String) :=
    match r with
    | .ok os => some (os.map (fun o => o.name))
    | .error _ => none
  /-- `none` on success, `some msg` on error. -/
  errOf (r : CResult (Array Obj.ObjFile)) : Option String :=
    match r with
    | .ok _ => none
    | .error d => some d.msg
  cases : List Case := [
    -- strong/weak symbol table
    eq "resolve-impl: duplicate strong defs rejected"
      (fun _ => errOf (Link.selectObjects #[obj "a.o" [sym "f" (some 0)], obj "b.o" [sym "f" (some 0)]] #[]))
      (some "multiple definition of `f'"),
    eq "resolve-impl: strong overrides weak"
      (fun _ => names (Link.selectObjects #[obj "a.o" [sym "f" (some 0)], obj "b.o" [sym "f" (some 0) .weak]] #[]))
      (some #["a.o", "b.o"]),
    eq "resolve-impl: two weak defs coexist"
      (fun _ => names (Link.selectObjects #[obj "a.o" [sym "f" (some 0) .weak], obj "b.o" [sym "f" (some 0) .weak]] #[]))
      (some #["a.o", "b.o"]),
    -- undefined references
    eq "resolve-impl: undefined strong ref rejected"
      (fun _ => errOf (Link.selectObjects #[obj "a.o" [sym "f" none]] #[]))
      (some "undefined reference to `f'"),
    eq "resolve-impl: weak undefined allowed"
      (fun _ => names (Link.selectObjects #[obj "a.o" [sym "f" none .weak]] #[]))
      (some #["a.o"]),
    -- archive extraction
    eq "resolve-impl: weak undefined does not pull member"
      (fun _ => names (Link.selectObjects #[obj "a.o" [sym "g" (some 0), sym "f" none .weak]]
        #[lib "l.a" [obj "m1.o" [sym "f" (some 0)]]]))
      (some #["a.o"]),
    eq "resolve-impl: member weak def satisfies strong ref"
      (fun _ => names (Link.selectObjects #[obj "a.o" [sym "f" none]]
        #[lib "l.a" [obj "m1.o" [sym "f" (some 0) .weak]]]))
      (some #["a.o", "m1.o"]),
    eq "resolve-impl: duplicate between input and pulled member rejected"
      (fun _ => errOf (Link.selectObjects #[obj "a.o" [sym "f" (some 0), sym "g" none]]
        #[lib "l.a" [obj "m1.o" [sym "f" (some 0), sym "g" (some 0)]]]))
      (some "multiple definition of `f'"),
    eq "resolve-impl: duplicate among pulled members rejected"
      (fun _ => errOf (Link.selectObjects #[obj "a.o" [sym "f" none, sym "g" none]]
        #[lib "l.a" [obj "m1.o" [sym "f" (some 0)], obj "m2.o" [sym "f" (some 0), sym "g" (some 0)]]]))
      (some "multiple definition of `f'"),
    eq "resolve-impl: rescan pulls from earlier archive"
      (fun _ => names (Link.selectObjects #[obj "a.o" [sym "f" none]]
        #[lib "l1.a" [obj "m1.o" [sym "h" (some 0)]],
          lib "l2.a" [obj "m2.o" [sym "f" (some 0), sym "h" none]]]))
      (some #["a.o", "m2.o", "m1.o"]),
    eq "resolve-impl: selection order inputs then members"
      (fun _ => names (Link.selectObjects #[obj "b.o" [sym "f" none]]
        #[lib "l.a" [obj "m1.o" [sym "f" (some 0)]]]))
      (some #["b.o", "m1.o"]),
    eq "resolve-impl: empty inputs and archives"
      (fun _ => names (Link.selectObjects #[] #[]))
      (some #[])
  ]

end Tests.Unit.Impl.W2_RESOLVE
