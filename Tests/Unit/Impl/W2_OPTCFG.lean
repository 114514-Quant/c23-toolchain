/-
  Tests.Unit.Impl.W2_OPTCFG — implementer-owned unit tests of task W2-OPTCFG (group "impl-w2-optcfg").
  Add focused tests for your own code here (test-driven). Every case must pass.
-/
import C23
import C23.Test.Unit
import Tests.Unit.IR

namespace Tests.Unit.Impl.W2_OPTCFG
open C23 C23.Test C23.IR Tests.Unit.IR

/-- Number of instructions in a list of blocks. -/
def icount (bs : List Block) : Nat := bs.foldl (fun a b => a + b.insts.size) 0

def labels (bs : List Block) : List Label := bs.map (·.label)

def term0 (bs : List Block) : Option Term := bs.head?.map (·.term)

/-- block 1 is an empty trampoline to 2 -/
def bsThread : List Block :=
    [blkOf 0 [.copy 0 .i32 (im 7)] (.jmp 1),
     blkOf 1 [] (.jmp 2),
     blkOf 2 [.bin 1 .add .i32 (rg 0) (im 1)] (.ret (some (rg 1)))]

/-- two empty blocks jumping to each other -/
def bsCycle : List Block :=
    [blkOf 0 [] (.jmp 1),
     blkOf 1 [] (.jmp 0)]

def bsOrphan : List Block :=
    [blkOf 0 [] (.jmp 1),
     blkOf 1 [] (.ret none),
     blkOf 2 [] (.ret none)]

def bsLoop : List Block :=
    [blkOf 0 [] (.br (im 1) 1 2),
     blkOf 1 [] (.jmp 0),
     blkOf 2 [] (.ret none)]

def bsBrTramp : List Block :=
    [blkOf 0 [] (.br (im 1) 1 2),
     blkOf 1 [] (.jmp 0),
     blkOf 2 [] (.ret none)]

def bsMerge : List Block :=
    [blkOf 0 [.copy 0 .i32 (im 5)] (.jmp 1),
     blkOf 1 [] (.ret (some (rg 0)))]

def bsDiamond : List Block :=
    [blkOf 0 [] (.br (im 1) 1 2),
     blkOf 1 [] (.jmp 3),
     blkOf 2 [] (.jmp 3),
     blkOf 3 [] (.ret none)]

/-- block 1 is empty and jumps back to the entry: merging it keeps target 0 alive -/
def bsBackJump : List Block :=
    [blkOf 0 [.copy 0 .i32 (im 1)] (.jmp 1),
     blkOf 1 [] (.jmp 0)]

/-- v1 uses v0, nothing uses v1: elimination must iterate -/
def bsDceChain : List Block :=
    [blkOf 0 [.bin 0 .add .i32 (im 1) (im 2), .bin 1 .add .i32 (rg 0) (im 3)] (.ret none)]

/-- the bin is dead; store and call have effects and must survive -/
def bsEffects : List Block :=
    [blkOf 0 [.bin 0 .add .i32 (im 1) (im 2), .store .i32 (slotv 0) (im 5),
              .call .none (glob "g") [] false 0] (.ret none)]

/-- jmp-trampolines: block 3 is orphaned by threading -/
def fTramp : Func := fnOf "f" [] .void
    [blkOf 0 [] (.jmp 1),
     blkOf 1 [] (.jmp 2),
     blkOf 2 [] (.ret none),
     blkOf 3 [] (.ret none)] 0

/-- branch targets are not threaded; both trampolines stay reachable -/
def fBrKeep : Func := fnOf "f" [] .void
    [blkOf 0 [.copy 0 .i32 (im 1)] (.br (rg 0) 1 3),
     blkOf 1 [] (.jmp 4),
     blkOf 2 [.bin 5 .add .i32 (im 1) (im 2)] (.ret none),
     blkOf 3 [] (.jmp 4),
     blkOf 4 [] (.ret none)] 1

def nb (f : Func) : Nat := f.blocks.size

def entryLbl (f : Func) : Option Label := (f.blocks[0]?).map (·.label)

def cases : List Case := [
    eq "optcfg: ult follows empty chain" (fun _ => Opt.ult 5 bsThread [] 1) 2,
    eq "optcfg: ult stops at nonempty" (fun _ => Opt.ult 5 bsThread [] 0) 0,
    eq "optcfg: ult terminates on cycle" (fun _ => Opt.ult 5 bsCycle [] 0) 0,
    eq "optcfg: ult terminates on cycle 2" (fun _ => Opt.ult 5 bsCycle [] 1) 1,
    eq "optcfg: ult of missing label" (fun _ => Opt.ult 5 bsThread [] 9) 9,
    eq "optcfg: thread retargets jmp" (fun _ => term0 (Opt.threadPass bsThread)) (some (.jmp 2)),
    eq "optcfg: thread keeps br" (fun _ => term0 (Opt.threadPass bsBrTramp))
      (some (.br (im 1) 1 2)),
    eq "optcfg: unreachable dropped" (fun _ => labels (Opt.removeUnreachable bsOrphan)) [0, 1],
    eq "optcfg: loop blocks kept" (fun _ => labels (Opt.removeUnreachable bsLoop)) [0, 1, 2],
    eq "optcfg: empty stays empty" (fun _ => Opt.removeUnreachable []) [],
    eq "optcfg: merge collapses chain" (fun _ => labels (Opt.mergeFix 2 bsMerge)) [0],
    eq "optcfg: merge keeps diamond" (fun _ => labels (Opt.mergeFix 4 bsDiamond)) [0, 1, 2, 3],
    eq "optcfg: merge absorbs backjump" (fun _ => term0 (Opt.mergeFix 2 bsBackJump))
      (some (.jmp 0)),
    eq "optcfg: dce iterates" (fun _ => icount (Opt.dceFix 2 bsDceChain)) 0,
    eq "optcfg: dce keeps effects" (fun _ => icount (Opt.dceFix 3 bsEffects)) 2,
    eq "optcfg: trampoline func blocks" (fun _ => nb (Opt.simplifyFunc fTramp)) 1,
    eq "optcfg: trampoline func entry" (fun _ => entryLbl (Opt.simplifyFunc fTramp)) (some 0),
    check "optcfg: trampoline func targets" (fun _ => Spec.branchTargetsExist (Opt.simplifyFunc fTramp)),
    check "optcfg: trampoline func unique" (fun _ => Spec.labelsUnique (Opt.simplifyFunc fTramp)),
    eq "optcfg: br trampolines kept" (fun _ => nb (Opt.simplifyFunc fBrKeep)) 4,
    check "optcfg: br func targets" (fun _ => Spec.branchTargetsExist (Opt.simplifyFunc fBrKeep)),
    check "optcfg: br func unique" (fun _ => Spec.labelsUnique (Opt.simplifyFunc fBrKeep)),
    check "optcfg: br func entry" (fun _ => entryLbl (Opt.simplifyFunc fBrKeep) == some 0)
  ]

def group : Group := { name := "impl-w2-optcfg", cases := cases }

end Tests.Unit.Impl.W2_OPTCFG
