/-
  C23.IR.Print — LOCKED (Leader-owned): human-readable IR dump (`c23cc --emit-ir`).
-/
import C23.Core.IR

namespace C23.IR

/-- Last component of a `repr` (e.g. `C23.IR.BinOp.add` → `add`). -/
def shortName (s : String) : String := (s.splitOn ".").getLastD s

def Ty.render : Ty → String
  | .i8 => "i8" | .i16 => "i16" | .i32 => "i32" | .i64 => "i64" | .f32 => "f32" | .f64 => "f64" | .f80 => "f80"

def Val.render : Val → String
  | .reg r => s!"%{r}"
  | .imm v => s!"{v}"
  | .fimm b => s!"0x{String.mk (Nat.toDigits 16 b)}"
  | .global s a => if a == 0 then s!"@{s}" else s!"@{s}+{a}"
  | .slot s a => if a == 0 then s!"$slot{s}" else s!"$slot{s}+{a}"

def Arg.render : Arg → String
  | .scalar t v => s!"{t.render} {v.render}"
  | .agg a i => s!"agg[{i.size}] {a.render}"

def Inst.render : Inst → String
  | .bin d op t a b => s!"%{d} = {shortName (reprStr op)} {t.render} {a.render}, {b.render}"
  | .un d op t a => s!"%{d} = {shortName (reprStr op)} {t.render} {a.render}"
  | .cmp d op t a b => s!"%{d} = cmp {shortName (reprStr op)} {t.render} {a.render}, {b.render}"
  | .conv d op f t a => s!"%{d} = {shortName (reprStr op)} {f.render} {a.render} to {t.render}"
  | .copy d t a => s!"%{d} = copy {t.render} {a.render}"
  | .load d t a => s!"%{d} = load {t.render} {a.render}"
  | .store t a v => s!"store {t.render} {v.render}, {a.render}"
  | .memcpy d s n => s!"memcpy {d.render}, {s.render}, {n}"
  | .memzero d n => s!"memzero {d.render}, {n}"
  | .call r c args v n =>
    let rs := match r with
      | .none => ""
      | .scalar d t => s!"%{d}:{t.render} = "
      | .agg d i => s!"agg[{i.size}] {d.render} = "
    s!"{rs}call {c.render}({", ".intercalate (args.map Arg.render)}){if v then s!" variadic/{n}" else ""}"
  | .alloca d s a => s!"%{d} = alloca {s.render} align {a}"
  | .vaStart ap => s!"va_start {ap.render}"
  | .vaArg d t ap => s!"%{d} = va_arg {t.render} {ap.render}"
  | .vaArgAgg d i ap => s!"va_arg agg[{i.size}] {ap.render} -> {d.render}"
  | .vaCopy d s => s!"va_copy {d.render}, {s.render}"
  | .trap => "trap"
  -- phase 2
  | .atomicLoad d t a => s!"%{d} = atomic_load {t.render} {a.render}"
  | .atomicStore t a v => s!"atomic_store {t.render} {v.render}, {a.render}"
  | .atomicRMW d op t a v => s!"%{d} = atomic_rmw {shortName (reprStr op)} {t.render} {a.render}, {v.render}"
  | .cmpxchg d t a e n => s!"%{d} = cmpxchg {t.render} {a.render}, {e.render}, {n.render}"
  | .fence sig => if sig then "signal_fence" else "fence"
  | .tlsAddr d sym off => s!"%{d} = tls_addr {sym}{if off == 0 then "" else s!"+{off}"}"
  | .dbgLoc l => s!"; line {l.line}:{l.col}"
  | .asm b =>
    let ops (os : List AsmOperand) : String := ", ".intercalate (os.map (fun o =>
      s!"\"{o.constraint}\"" ++ (match o.dst with | some d => s!" %{d}" | none => "") ++
        (match o.val with | some v => s!" {v.render}" | none => "") ++
        (match o.addr with | some v => s!" [{v.render}]" | none => "")))
    s!"asm{if b.isVolatile then " volatile" else ""} {reprStr b.template} : {ops b.outputs} : {ops b.inputs} : {", ".intercalate b.clobbers}"
  | .frameAddr d l => s!"%{d} = frame_address {l}"
  | .retAddr d l => s!"%{d} = return_address {l}"

def Term.render : Term → String
  | .ret none => "ret"
  | .ret (some v) => s!"ret {v.render}"
  | .jmp l => s!"jmp L{l}"
  | .br c t f => s!"br {c.render}, L{t}, L{f}"
  | .switch v t cs d => s!"switch {t.render} {v.render} [{", ".intercalate (cs.map (fun (k, l) => s!"{k}: L{l}"))}] default L{d}"
  | .unreachable => "unreachable"

def Func.render (f : Func) : String := Id.run do
  let mut out := s!"func {f.name}({", ".intercalate (f.params.map (fun p => match p with
    | .scalar r t => s!"%{r}:{t.render}" | .agg s i => s!"agg[{i.size}] $slot{s}"))}) -> {shortName (reprStr f.ret)}\n"
  for i in [0:f.slots.size] do
    out := out ++ s!"  $slot{i}: size {f.slots[i]!.size} align {f.slots[i]!.align}\n"
  for b in f.blocks do
    out := out ++ s!"L{b.label}:\n"
    for i in b.insts do out := out ++ s!"  {i.render}\n"
    out := out ++ s!"  {b.term.render}\n"
  return out

def Module.render (m : Module) : String := Id.run do
  let mut out := ""
  for g in m.globals do
    out := out ++ s!"global {g.name} size {g.size} align {g.align}{if g.init.isNone then " bss" else ""}\n"
  for f in m.funcs do out := out ++ f.render
  return out

end C23.IR
