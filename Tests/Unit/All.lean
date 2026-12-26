/- LOCKED (Leader-owned): registry of unit test groups. -/
import Tests.Unit.Lex
import Tests.Unit.Literal
import Tests.Unit.PPIf
import Tests.Unit.PPMacro
import Tests.Unit.PPDir
import Tests.Unit.Parse
import Tests.Unit.SemaCore
import Tests.Unit.IR
import Tests.Unit.X86
import Tests.Unit.ObjLink
import Tests.Unit.CG
import Tests.Unit.Impl.W2_LEX
import Tests.Unit.Impl.W2_LIT
import Tests.Unit.Impl.W2_PPIF
import Tests.Unit.Impl.W2_PPMAC
import Tests.Unit.Impl.W2_PPDIR
import Tests.Unit.Impl.W2_PEXPR
import Tests.Unit.Impl.W2_PDECL
import Tests.Unit.Impl.W2_PSTMT
import Tests.Unit.Impl.W2_STYPES
import Tests.Unit.Impl.W2_SLAYOUT
import Tests.Unit.Impl.W2_SCONST
import Tests.Unit.Impl.W2_INTERP
import Tests.Unit.Impl.W2_IRVERIFY
import Tests.Unit.Impl.W2_OPTFOLD
import Tests.Unit.Impl.W2_OPTCFG
import Tests.Unit.Impl.W2_CGISEL
import Tests.Unit.Impl.W2_CGFLOAT
import Tests.Unit.Impl.W2_CGABI
import Tests.Unit.Impl.W2_REGALLOC
import Tests.Unit.Impl.W2_FRAME
import Tests.Unit.Impl.W2_ENCINT
import Tests.Unit.Impl.W2_ENCSSE
import Tests.Unit.Impl.W2_DECODE
import Tests.Unit.Impl.W2_ASMTEXT
import Tests.Unit.Impl.W2_ASSEMBLE
import Tests.Unit.Impl.W2_ELFREL
import Tests.Unit.Impl.W2_ELFEXEC
import Tests.Unit.Impl.W2_AR
import Tests.Unit.Impl.W2_RESOLVE
import Tests.Unit.Impl.W2_LAYOUT
import Tests.Unit.Impl.W2_DRIVER
import Tests.Unit.Impl.W2_SDECL
import Tests.Unit.Impl.W2_SEXPR
import Tests.Unit.Impl.W2_SOPS
import Tests.Unit.Impl.W2_SINIT
import Tests.Unit.Impl.W2_SSTMT
import Tests.Unit.Impl.W2_LEXPR
import Tests.Unit.Impl.W2_LSTMT
import Tests.Unit.Impl.W2_LBUILTIN
import Tests.Unit.P2.DRIVER
import Tests.Unit.P2.ASMEXT
import Tests.Unit.P2.ATOMIC
import Tests.Unit.P2.INLINEASM
import Tests.Unit.P2.DWARF
import Tests.Unit.P2.LINK
import Tests.Unit.P2.OPTSSA
import Tests.Unit.P2.OPTINLINE
import Tests.Unit.P2.OPTLOOP
import Tests.Unit.P2.DBGCFI
import Tests.Unit.P3.COMPLEX
import Tests.Unit.P3.CONSTEXPR
import Tests.Unit.P3.BITINT
import Tests.Unit.P3.PIC
import Tests.Unit.P3.PPOPTS
import Tests.Unit.P3.SHARED
import Tests.Unit.P3.L1WARN
import Tests.Unit.P3.ASMHI8
import Tests.Unit.P3.L2CASE
import Tests.Unit.P3.L2ALIGN
import Tests.Unit.P3.L2BUILTIN
import Tests.Unit.P3.BITINT2
import Tests.Unit.P3.DFPFRONT

namespace Tests.Unit

def allGroups : List C23.Test.Group := [
  Lex.group,
  Literal.group,
  PPIf.group,
  PPMacro.group,
  PPDir.group,
  Parse.group,
  SemaCore.group,
  IR.group,
  X86.group,
  ObjLink.group,
  CG.group,
  Impl.W2_LEX.group,
  Impl.W2_LIT.group,
  Impl.W2_PPIF.group,
  Impl.W2_PPMAC.group,
  Impl.W2_PPDIR.group,
  Impl.W2_PEXPR.group,
  Impl.W2_PDECL.group,
  Impl.W2_PSTMT.group,
  Impl.W2_STYPES.group,
  Impl.W2_SLAYOUT.group,
  Impl.W2_SCONST.group,
  Impl.W2_INTERP.group,
  Impl.W2_IRVERIFY.group,
  Impl.W2_OPTFOLD.group,
  Impl.W2_OPTCFG.group,
  Impl.W2_CGISEL.group,
  Impl.W2_CGFLOAT.group,
  Impl.W2_CGABI.group,
  Impl.W2_REGALLOC.group,
  Impl.W2_FRAME.group,
  Impl.W2_ENCINT.group,
  Impl.W2_ENCSSE.group,
  Impl.W2_DECODE.group,
  Impl.W2_ASMTEXT.group,
  Impl.W2_ASSEMBLE.group,
  Impl.W2_ELFREL.group,
  Impl.W2_ELFEXEC.group,
  Impl.W2_AR.group,
  Impl.W2_RESOLVE.group,
  Impl.W2_LAYOUT.group,
  Impl.W2_DRIVER.group,
  Impl.W2_SDECL.group,
  Impl.W2_SEXPR.group,
  Impl.W2_SOPS.group,
  Impl.W2_SINIT.group,
  Impl.W2_SSTMT.group,
  Impl.W2_LEXPR.group,
  Impl.W2_LSTMT.group,
  Impl.W2_LBUILTIN.group,
  P2.DRIVER.group,
  P2.ASMEXT.group,
  P2.ATOMIC.group,
  P2.INLINEASM.group,
  P2.DWARF.group,
  P2.LINK.group,
  P2.OPTSSA.group,
  P2.OPTINLINE.group,
  P2.OPTLOOP.group,
  P2.DBGCFI.group,
  P3.COMPLEX.group,
  P3.CONSTEXPR.group,
  P3.BITINT.group,
  P3.PIC.group,
  P3.PPOPTS.group,
  P3.SHARED.group,
  P3.L1WARN.group,
  P3.ASMHI8.group,
  P3.L2CASE.group,
  P3.L2ALIGN.group,
  P3.L2BUILTIN.group,
  P3.BITINT2.group,
  P3.DFPFRONT.group
]

end Tests.Unit
