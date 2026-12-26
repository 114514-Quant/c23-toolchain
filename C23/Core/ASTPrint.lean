/-
  C23.Core.ASTPrint — LOCKED canonical printers (Leader-owned), used as the expected-output format
  of parser unit tests:
  * `Expr.canon`: fully parenthesised C expression, e.g. `a+b*c` ⇒ `(a + (b * c))`,
    `f(x, y)[2]` ⇒ `f(x, y)[2]`, `-x` ⇒ `(-x)`, `x++` ⇒ `(x++)`, `(int)x` ⇒ `((int)x)`,
    `a ? b : c` ⇒ `(a ? b : c)`, `a = b` ⇒ `(a = b)`, `a, b` ⇒ `(a , b)`, `s.f`/`p->f` unchanged,
    constants print their value (`0x10` ⇒ `16`), strings print escaped units.
  * `Derived` explanation for declarators: `int *a[3]` ⇒ `a: array[3] of pointer to int`.
-/
import C23.Core.AST

namespace C23.AST

def unaryText : UnaryOp → String
  | .plus => "+" | .neg => "-" | .bitNot => "~" | .logNot => "!" | .deref => "*" | .addrOf => "&"
  | .preInc => "++" | .preDec => "--" | .postInc => "++" | .postDec => "--"

def binaryText : BinaryOp → String
  | .mul => "*" | .div => "/" | .mod => "%" | .add => "+" | .sub => "-" | .shl => "<<" | .shr => ">>"
  | .lt => "<" | .gt => ">" | .le => "<=" | .ge => ">=" | .eq => "==" | .ne => "!="
  | .bitAnd => "&" | .bitXor => "^" | .bitOr => "|" | .logAnd => "&&" | .logOr => "||"

def specText : DeclSpec → String
  | .storage s => match s with
    | .auto => "auto" | .constexpr => "constexpr" | .extern => "extern" | .register => "register"
    | .static => "static" | .threadLocal => "thread_local" | .typedef => "typedef"
  | .qual q => match q with | .const => "const" | .restrict => "restrict" | .volatile => "volatile" | .atomic => "_Atomic"
  | .funcSpec f => match f with | .inline => "inline" | .noreturn => "_Noreturn"
  | .align _ => "alignas(...)"
  | .attrs _ => "[[...]]"
  | .typeSpec t => match t with
    | .void => "void" | .char => "char" | .short => "short" | .int => "int" | .long => "long"
    | .float => "float" | .double => "double" | .signed => "signed" | .unsigned => "unsigned"
    | .bool => "bool" | .complex => "_Complex" | .decimal32 => "_Decimal32" | .decimal64 => "_Decimal64"
    | .decimal128 => "_Decimal128" | .bitInt _ => "_BitInt(...)" | .atomic _ => "_Atomic(...)"
    | .record u _ tag _ _ => (if u then "union " else "struct ") ++ tag.getD "<anon>"
    | .enum _ tag _ _ _ => "enum " ++ tag.getD "<anon>"
    | .typedefName n _ => n
    | .typeofExpr _ u => if u then "typeof_unqual(expr)" else "typeof(expr)"
    | .typeofType _ u => if u then "typeof_unqual(type)" else "typeof(type)"
    | .vaList => "__builtin_va_list"

def specsText (ss : List DeclSpec) : String := " ".intercalate (ss.map specText)

def encPrefix : Encoding → String
  | .plain => "" | .utf8 => "u8" | .utf16 => "u" | .utf32 => "U" | .wide => "L"

def unitsText (us : Array Nat) : String :=
  us.foldl (fun acc u =>
    if u == 34 then acc ++ "\\\"" else if u == 92 then acc ++ "\\\\"
    else if 32 ≤ u && u < 127 then acc.push (Char.ofNat u)
    else acc ++ s!"\\x{String.mk (Nat.toDigits 16 u)}") ""

mutual
  partial def Expr.canon : Expr → String
    | .ident n _ => n
    | .intLit v _ u s _ =>
      let suf := match s with | .none => "" | .long => "l" | .llong => "ll" | .bitInt => "wb"
      s!"{v}" ++ (if u then "u" else "") ++ suf
    | .floatLit f s _ =>
      let e := if f.base2 then "p" else "e"
      let suf := match s with | .none => "" | .f => "f" | .l => "l" | .df => "df" | .dd => "dd" | .dl => "dl"
      s!"<float {f.mant}{e}{f.exp}{suf}>"
    | .charLit e v _ => s!"{encPrefix e}'{v}'"
    | .strLit e us _ => s!"{encPrefix e}\"{unitsText us}\""
    | .boolLit b _ => if b then "true" else "false"
    | .nullptr _ => "nullptr"
    | .generic c as _ => s!"_Generic({c.canon}, " ++ ", ".intercalate (as.map (fun (t, e) =>
        (match t with | some tn => tn.canon | none => "default") ++ ": " ++ e.canon)) ++ ")"
    | .unary op e _ => match op with
      | .postInc | .postDec => s!"({e.canon}{unaryText op})"
      | _ => s!"({unaryText op}{e.canon})"
    | .binary op a b _ => s!"({a.canon} {binaryText op} {b.canon})"
    | .assign none a b _ => s!"({a.canon} = {b.canon})"
    | .assign (some op) a b _ => s!"({a.canon} {binaryText op}= {b.canon})"
    | .cond c t e _ => s!"({c.canon} ? {t.canon} : {e.canon})"
    | .comma a b _ => s!"({a.canon} , {b.canon})"
    | .cast tn e _ => s!"(({tn.canon}){e.canon})"
    | .sizeofExpr e _ => s!"sizeof({e.canon})"
    | .sizeofType tn _ => s!"sizeof({tn.canon})"
    | .alignofType tn _ => s!"alignof({tn.canon})"
    | .call f args _ => s!"{f.canon}(" ++ ", ".intercalate (args.map Expr.canon) ++ ")"
    | .index a i _ => s!"{a.canon}[{i.canon}]"
    | .member e n arrow _ => s!"{e.canon}{if arrow then "->" else "."}{n}"
    | .compoundLit _ tn _ _ => s!"(({tn.canon})\{...})"
    | .vaArg ap tn _ => s!"__builtin_va_arg({ap.canon}, {tn.canon})"
    | .offsetOf tn _ _ => s!"__builtin_offsetof({tn.canon}, ...)"
    | .stmtExpr _ _ => "({...})"
    | .alignofExpr e _ => s!"alignof({e.canon})"
    | .typesCompatible a b _ => s!"__builtin_types_compatible_p({a.canon}, {b.canon})"
    | .chooseExpr c a b _ => s!"__builtin_choose_expr({c.canon}, {a.canon}, {b.canon})"

  partial def TypeName.canon (tn : TypeName) : String :=
    let base := specsText tn.specs
    if tn.decl.derived.isEmpty then base else s!"{base} {Derived.explainList tn.decl.derived}"

  /-- Explain derivations from the identifier outward, e.g. `[array 3, pointer]` ⇒
      `array[3] of pointer to`. -/
  partial def Derived.explainList (ds : List Derived) : String :=
    " ".intercalate (ds.map Derived.explain)

  partial def Derived.explain : Derived → String
    | .pointer qs _ => (if qs.isEmpty then "" else " ".intercalate (qs.map (fun q => specText (.qual q))) ++ " ") ++ "pointer to"
    | .array _ _ .none _ => "array[] of"
    | .array _ _ .star _ => "array[*] of"
    | .array _ st (.expr e) _ => s!"array[{if st then "static " else ""}{e.canon}] of"
    | .func ps v _ =>
      let params := ps.map (fun p =>
        let b := specsText p.specs
        if p.decl.derived.isEmpty then b else s!"{b} {Derived.explainList p.decl.derived}")
      let params := if v then params ++ ["..."] else params
      s!"function({", ".intercalate params}) returning"
    | .funcOld ns _ => s!"function({", ".intercalate ns}) returning"
end

/-- `name: <derivations> <specifiers>`, e.g. `fp: pointer to function(int) returning int`. -/
def explainDeclarator (specs : List DeclSpec) (d : Declarator) : String :=
  let n := d.name.getD "<abstract>"
  if d.derived.isEmpty then s!"{n}: {specsText specs}"
  else s!"{n}: {Derived.explainList d.derived} {specsText specs}"

end C23.AST
