/-
  Tests.Unit.P2.DBGCFI — unit tests of task PH2-DBG-CFI (group "p2-dbgcfi", ELEC-500 Known
  Limitations DBG1): `.debug_frame` CIE/FDE encoding from `.cfi_*` rows, `.cfi_*` printing and
  parsing (both `%reg` and DWARF-number forms), and the `-g` prologue/epilogue CFI + entry line
  row emitted by `CG.Frame.finalize`.
-/
import C23
import C23.Asm.Dwarf
import C23.CG.Main
import C23.Test.Unit

namespace Tests.Unit.P2.DBGCFI
open C23 C23.Asm C23.Obj C23.Test C23.X86

/-! ## Helpers -/

def rd32 (d : Array UInt8) (i : Nat) : Nat :=
  d[i]!.toNat + 256 * (d[i+1]!.toNat + 256 * d[i+2]!.toNat + 256 * d[i+3]!.toNat)

def rd64 (d : Array UInt8) (i : Nat) : Nat :=
  d[i]!.toNat + 256 * (d[i+1]!.toNat + 256 * (d[i+2]!.toNat + 256 * (d[i+3]!.toNat +
  256 * (d[i+4]!.toNat + 256 * (d[i+5]!.toNat + 256 * d[i+7]!.toNat)))))

/-- Does `hay` contain `needle` at index `i`? -/
def seqAt (hay needle : Array UInt8) (i : Nat) : Bool :=
  (List.range needle.size).all (fun j => hay[i + j]! == needle[j]!)

/-- One CFI row in section 0 (`.text`). -/
def cfiRow (off : Nat) (op : Cfi) : CfiRow := { sec := 0, op := op, offset := off }

def frameBytes (rows : Array CfiRow) : Array UInt8 := (buildDebugFrame rows).data
def frameRels (rows : Array CfiRow) : Array Obj.Reloc := (buildDebugFrame rows).relocs

/-- One row at offset 1, proc from 0 to 4: FDE body = 20 header bytes + 3 op bytes. -/
def sampleBytes : Array UInt8 :=
  frameBytes #[cfiRow 0 .startproc, cfiRow 1 (.defCfaOffset 16), cfiRow 4 .endproc]

def sampleRels : Array Obj.Reloc :=
  frameRels #[cfiRow 0 .startproc, cfiRow 1 (.defCfaOffset 16), cfiRow 4 .endproc]

def twoProcRels : Array Obj.Reloc :=
  frameRels #[cfiRow 0 .startproc, cfiRow 4 .endproc,
    cfiRow 8 .startproc, cfiRow 12 .endproc]

/-- Section names `buildDebugSections` produces for a `-g` input with (or without) CFI rows. -/
def secNames (cfis : Array CfiRow) (withLine : Bool) : List String :=
  let inp : DebugInput :=
    if withLine then
      { files := #[(1, "t.c")]
        rows := #[{ sec := 0, offset := 0, file := 1, line := 5, col := 0 }]
        cfis := cfis }
    else { cfis := cfis }
  match buildDebugSections inp with
  | .ok s => s.toList.map (fun s => s.name)
  | .error _ => []

def parseOf (src : String) : List AsmItem :=
  match Asm.parseAsm "t.s" src with
  | .ok p => p.toList
  | .error _ => []

def isCfi (it : AsmItem) : Bool := match it with | .instr (.cfi _) => true | _ => false
def hasCfi (p : AsmProgram) (d : Cfi) : Bool := p.any (fun it => it == .instr (.cfi d))

def finProg (dbg : Bool) : AsmProgram :=
  match CG.finalize { name := "f", items := #[.instr .ret] } dbg 7 with
  | .ok p => p
  | .error _ => #[]

/-! ## Cases -/

/-- Unterminated proc: dropped by `buildDebugFrame`. -/
def unterminatedRows : Array CfiRow :=
  #[cfiRow 0 .startproc, cfiRow 1 (.defCfaOffset 16), cfiRow 5 (.offset .rbp (-16))]

def byteCases : List Case :=
  [ eq "p2-dbgcfi:dwarf-reg-num" (fun _ =>
      (dwarfRegNum .rax, dwarfRegNum .rdx, dwarfRegNum .rcx, dwarfRegNum .rbx,
        dwarfRegNum .rsi, dwarfRegNum .rdi, dwarfRegNum .rbp, dwarfRegNum .rsp,
        dwarfRegNum .r8, dwarfRegNum .r15))
      (0, 1, 2, 3, 4, 5, 6, 7, 8, 15)
  , check "p2-dbgcfi:cie-header" (fun _ =>
      (frameBytes #[]).size == 18 && rd32 (frameBytes #[]) 0 == 14
        && seqAt (frameBytes #[]) frameCieBody 4)
      "CIE header layout"
  , check "p2-dbgcfi:fde-layout" (fun _ =>
      sampleBytes.size == 45 && rd32 sampleBytes 18 == 23 && rd32 sampleBytes 22 == 0
        && rd64 sampleBytes 26 == 0 && rd64 sampleBytes 34 == 4
        && seqAt sampleBytes #[0x41, 0x0e, 0x10] 42)
      "FDE layout"
  , check "p2-dbgcfi:fde-relocs" (fun _ =>
      sampleRels.size == 2 && sampleRels[0]!.offset == 22
        && sampleRels[0]!.type == .abs32 && sampleRels[0]!.sym == ".debug_frame"
        && sampleRels[0]!.addend == 0 && sampleRels[1]!.offset == 26
        && sampleRels[1]!.type == .abs64 && sampleRels[1]!.sym == ".text"
        && sampleRels[1]!.addend == 0)
      "FDE relocations"
  , check "p2-dbgcfi:two-procs" (fun _ =>
      twoProcRels.toList.map (fun r => r.offset) == [22, 26, 46, 50])
      "two FDEs"
  , check "p2-dbgcfi:unterminated-dropped" (fun _ =>
      (frameBytes unterminatedRows).size == 18 && (frameRels unterminatedRows).isEmpty)
      "unterminated proc dropped"
  ]

/-! ## Op encoding cases -/

def opCases : List Case :=
  [ eq "p2-dbgcfi:advance-opcodes" (fun _ =>
      (frameOps #[cfiRow 63 .endproc] 0, frameOps #[cfiRow 64 .endproc] 0,
        frameOps #[cfiRow 255 .endproc] 0, frameOps #[cfiRow 256 .endproc] 0,
        frameOps #[cfiRow 70000 .endproc] 0))
      (#[0x7f], #[0x02, 0x40], #[0x02, 0xff], #[0x03, 0x00, 0x01],
        #[0x04, 0x70, 0x11, 0x01, 0x00])
  , eq "p2-dbgcfi:op-encodings" (fun _ =>
      (frameOps #[cfiRow 0 (.defCfa .rsp 8)] 0, frameOps #[cfiRow 0 (.defCfa .rbp 16)] 0,
        frameOps #[cfiRow 0 (.defCfaOffset 16)] 0,
        frameOps #[cfiRow 0 (.defCfaRegister .rbp)] 0,
        frameOps #[cfiRow 0 (.offset .rbp (-16))] 0,
        frameOps #[cfiRow 0 (.offset .rsi (-24))] 0,
        frameOps #[cfiRow 0 (.restore .rbx)] 0,
        frameOps #[cfiRow 0 .rememberState] 0,
        frameOps #[cfiRow 0 .restoreState] 0))
      (#[0x0c, 0x07, 0x08], #[0x0c, 0x06, 0x10], #[0x0e, 0x10], #[0x0d, 0x06],
        #[0x86, 0x02], #[0x84, 0x03], #[0xc3], #[0x0a], #[0x0b])
  , eq "p2-dbgcfi:prologue-ops" (fun _ =>
      frameOps #[cfiRow 1 (.defCfaOffset 16), cfiRow 2 (.offset .rbp (-16)),
        cfiRow 3 (.defCfaRegister .rbp)] 0)
      #[0x41, 0x0e, 0x10, 0x41, 0x86, 0x02, 0x41, 0x0d, 0x06]
  ]


/-! ## Parser cases -/

def parseCases : List Case :=
  [ eq "p2-dbgcfi:parse-reg-form" (fun _ =>
      parseOf ".cfi_startproc\n.cfi_def_cfa %rsp, 8\n.cfi_offset %rbp, -16\n.cfi_endproc\n")
      [.instr (.cfi .startproc), .instr (.cfi (.defCfa .rsp 8)),
        .instr (.cfi (.offset .rbp (-16))), .instr (.cfi .endproc)]
  , eq "p2-dbgcfi:parse-dwarf-num" (fun _ =>
      parseOf ".cfi_def_cfa 7, 8\n.cfi_offset 6, -16\n.cfi_restore 3\n")
      [.instr (.cfi (.defCfa .rsp 8)), .instr (.cfi (.offset .rbp (-16))),
        .instr (.cfi (.restore .rbx))]
  , check "p2-dbgcfi:parse-unknown-skipped" (fun _ =>
      parseOf ".cfi_sections .eh_frame\n.cfi_personality 1, x\n.cfi_lsda 1, y\n" == [])
      "unknown .cfi_* directives are skipped"
  , check "p2-dbgcfi:parse-roundtrip" (fun _ =>
      let src := ".cfi_startproc\n.cfi_remember_state\n.cfi_restore_state\n.cfi_endproc\n"
      let out := Asm.printAsm ((Asm.parseAsm "t.s" src).toOption.getD #[])
      let ls := out.splitOn "\n"
      [".cfi_startproc", ".cfi_remember_state", ".cfi_restore_state", ".cfi_endproc"].all
        (fun s => ls.any (fun l => l.trim == s)))
      "printAsm round-trips .cfi_* directives"
  , check "p2-dbgcfi:print-cfi" (fun _ =>
      let ds : List Cfi := [.startproc, .endproc, .defCfa .rsp 8, .defCfaOffset 16,
        .defCfaRegister .rbp, .offset .rbp (-16), .restore .rbx, .rememberState, .restoreState]
      ds.all (fun d =>
        let s := printCfi d
        s.startsWith ".cfi_" &&
        ((Asm.parseAsm "t.s" (s ++ "\n")).toOption.getD #[]).toList == [.instr (.cfi d)]))
      "printCfi round-trips through the parser"
  ]

/-! ## Codegen cases -/

def cgCases : List Case :=
  [ check "p2-dbgcfi:cg-dbg" (fun _ =>
      let p := finProg true
      hasCfi p .startproc && hasCfi p .endproc
        && hasCfi p (.defCfaOffset 16) && hasCfi p (.offset .rbp (-16))
        && hasCfi p (.defCfaRegister .rbp) && hasCfi p (.restore .rbp)
        && hasCfi p (.defCfa .rsp 8)
        && p.any (fun it => match it with | .instr (.dbgLoc _ 7 _) => true | _ => false)
        && (p.findIdx? (fun it => it == .instr (.cfi .startproc))).getD 999
          < (p.findIdx? (fun it => it == .instr (.cfi (.defCfaOffset 16)))).getD 0
        && (p.findIdx? (fun it => it == .instr (.cfi (.defCfaRegister .rbp)))).getD 999
          < (p.findIdx? (fun it => it == .instr (.cfi .endproc))).getD 0)
      "prologue/epilogue CFI and entry line row under -g"
  , check "p2-dbgcfi:cg-nodbg" (fun _ =>
      let p := finProg false
      !(p.any isCfi) && !(p.any (fun it => match it with | .loc _ _ _ => true | _ => false)))
      "no CFI or line rows without -g"
  , check "p2-dbgcfi:sections-gate" (fun _ =>
      !(secNames #[] true).contains ".debug_frame"
        && (secNames #[] true).length == 5
        && (secNames #[cfiRow 0 .startproc, cfiRow 4 .restoreState] true).contains ".debug_frame"
        && (secNames #[cfiRow 0 .startproc, cfiRow 4 .restoreState] true).length == 6)
      ".debug_frame only emitted when CFI rows exist"
  ]

def allCases : List Case := byteCases ++ opCases ++ parseCases ++ cgCases

def group : Group := { name := "p2-dbgcfi", cases := allCases }

end Tests.Unit.P2.DBGCFI
