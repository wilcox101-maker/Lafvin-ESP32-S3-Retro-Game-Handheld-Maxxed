#!/usr/bin/env python3
"""Copies Gwenesis's old Z80 core with everything changed that the new one does differently on purpose, so that games
can be compared frame by frame. This is the complete list of those differences.

    corrected_z80.py <cpus/Z80 folder> <copy>
"""
import pathlib, re, shutil, sys

src, dst = map(pathlib.Path, sys.argv[1:3])
shutil.copytree(src, dst, dirs_exist_ok=True)


def edit(name, *pairs):
    text = (dst / name).read_text()
    for old, new, count in pairs:
        assert text.count(old) == count, (name, old, text.count(old))
        text = text.replace(old, new)
    (dst / name).write_text(text)


edit("Z80.c",
     # 1. Taking an interrupt costs 13 cycles, 19 in mode 2 (it was free), and happens before the next instruction,
     #    not after it
     ("    while(R->ICount>0)\n    {\n", """    while(R->ICount>0)
    {
      if(!after_ei&&R->IRequest!=INT_NONE)
      {
        int on=R->IFF&IFF_1;
        IntZ80(R,R->IRequest);
        if(on) R->ICount-=(R->IFF&IFF_IM2)? 19:13;
      }
      after_ei=0;
      if(R->IFF&IFF_HALT) { R->ICount-=(R->ICount+3)/4*4;break; } /* 2. */
""", 1),
     ("      if(!(R->IFF&IFF_EI))", "      if(1) ; else if(!(R->IFF&IFF_EI))", 1),
     # The old core left HALT on any interrupt request, also with interrupts off
     ("if(R->IFF&IFF_HALT) { R->PC.W++;", "if((R->IFF&IFF_HALT)&&(R->IFF&IFF_1)) { R->PC.W++;", 1),
     ("static void CodesCB(", "static int after_ei;\nstatic void CodesCB(", 1),
     # 3. An instruction behind a DD or FD prefix that means nothing for it takes its usual time, not none
     ("  R->ICount-=CyclesXX[I];\n", "  R->ICount-=CyclesXX[I]? CyclesXX[I]:I==PFX_CB? 0:4+(I==PFX_ED? 0:Cycles[I]);\n", 2))
edit("Codes.h",
     # 2. HALT waits in steps of 4 cycles and goes on where the slice ended
     ("  R->IBackup=0;\n  R->ICount=0;\n", "", 1),
     # 4. The instruction after EI may fall in the next slice
     ("""  if(!(R->IFF&(IFF_1|IFF_EI)))
  {
    R->IFF|=IFF_2|IFF_EI;
    R->IBackup=R->ICount;
    R->ICount=1;
  }
""", "  R->IFF|=IFF_1|IFF_2;after_ei=1;\n", 1))
text = (dst / "CodesED.h").read_text()
# 5. LDIR and LDDR, stopped half way by the end of a slice: P/V says so, not N
text = text.replace("if(R->BC.W) { R->AF.B.l|=N_FLAG;R->PC.W-=2; }", "if(R->BC.W) { R->AF.B.l|=P_FLAG;R->PC.W-=2; }")
# 6. The time of each write inside LDIR and LDDR: after 16 of the 21 cycles, as with LDI, not before all of them
text, n = re.subn(r"    WrZ80\(R->DE\.W(..),RdZ80\(R->HL\.W(..)\)\);\n    --R->BC\.W;R->ICount-=21;",
                  r"    R->ICount-=16;WrZ80(R->DE.W\1,RdZ80(R->HL.W\2));\n    --R->BC.W;R->ICount-=5;", text)
assert n == 2
(dst / "CodesED.h").write_text(text)
# 7. Instructions on half of IX or IY take 8 cycles, 11 with a byte, not 9
text = (dst / "Tables.h").read_text()
a = text.index("CyclesXX[256]")
b = text.index("};", a)
rows = re.findall(r"\d+", text[text.index("{", a):b])
assert len(rows) == 256
rows = [("11" if i in (0x26, 0x2E) else "8") if r == "9" else r for i, r in enumerate(rows)]
text = text[:text.index("{", a)] + "{" + ",".join(rows) + text[b:]
(dst / "Tables.h").write_text(text)
