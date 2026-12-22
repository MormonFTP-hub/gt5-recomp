#!/usr/bin/env python3
"""Rewrite the lifted game code so the compiler can keep the game's registers in the PC's own (GT5_PPU_FAST).

    ppu_opt.py <generated folder> <output folder> [--natives ppu_natives.txt] [--jobs N] [--check-mfcr]

The lifter turns each PowerPC function into a C++ function whose every register is a field of ppu_context, and every
call goes out with all of them in memory. This step reads that text as it stands (no re-lift, and the pins of
src/native/ppu_natives.txt stay valid) and writes a copy in which

  * a function keeps the registers it uses in C locals. What it has to write back before a call, and read again after
    one, comes from looking at the whole game: which registers each function reads from its caller (ref), may change
    (mod), and what its callers read afterwards (retl). A call through a pointer follows the console's calling rules;
    the registers those rules say a function must preserve (r1, r2, r13-r31, f14-f31, v20-v31, cr2-cr4) are always
    written back before any call and any return, whatever the analysis says;
  * a comparison whose only reader is the branch after it becomes a C comparison, and condition fields nobody reads
    are not written;
  * tail calls are tail calls ([[clang::musttail]]), so nothing has to be drained after a call;
  * loads, stores, reservations and calls through pointers are those of the runtime's ppu_fast.h.

Left as the lifter wrote them (only their memory accesses change): the functions setjmp_patch.py worked on, the game's
setjmp and longjmp, and any function with a line this script does not know. A hook or wrap of ppu_natives.txt is put in
here, with scripts/ppu_native_patch.py's text: its function counts as one that reads and changes everything, and its
callers see every register. `leaf` lines are not used: this step does the same for every function.

Output: one ppu_recomp_NNN.cpp for each lifted file, ppu_recomp_table.cpp and ppu_recomp.h, written only when their
text changed. The text is checked against the original by wip_v0102/deck1221/ppub: every function of the game run in
both forms from the same random state, registers, memory, calls and their arguments compared.
"""
import collections
import importlib.util
import multiprocessing as mp
import os
import re
import sys
import time

GP,FP,VR,CRB,XER,CTR=0,32,64,96,104,105
G_=lambda *r: sum(1<<x for x in r)
NVG=G_(1,2,13,*range(14,32)); NVF=G_(*[FP+i for i in range(14,32)]); NVV=G_(*[VR+i for i in range(20,32)]); NVC=G_(CRB+2,CRB+3,CRB+4)
NV=NVG|NVF|NVV|NVC
CRALL=G_(*[CRB+i for i in range(8)])
ALL=(1<<106)-1
LOCAL=ALL&~CRALL            # what lives in C locals: gpr fpr vr xer ctr (cr stays in ctx, dead writes dropped)
RETB=G_(3,4,FP+1,FP+2,FP+3,FP+4,VR+2)|1<<XER     # returned by the ABI, XER kept
# a bctrl's callee reads its arguments and whatever it must preserve; r0/f0/v0,v1,v14-19 and CR0,1,5-7 are dead there
ARGV=G_(*[VR+i for i in range(2,14)])
INDREF=(G_(*range(1,32))|G_(*[FP+i for i in range(1,32)])|ARGV|NVV|NVC|1<<XER|1<<CTR)
# firmware calls and lv2 syscalls take their arguments in r3-r12 and f1-f13 and keep the non-volatile registers
INDKEEP=RETB|NV                  # everything else is dead after a call through a pointer (checked over the whole game: t2.py)
HLEREF=(G_(*range(1,32))|G_(*[FP+i for i in range(1,32)])|ARGV|NVV|NVC|1<<XER)
HLE=re.compile(r'^ps3_hle_call\((?:0x[0-9A-Fa-f]+|\d+)u?, ctx\); return;(?:\s*/\*.*\*/)?$')
SYS=re.compile(r'^lv2_syscall\(ctx\);$')
REG=re.compile(r'(&?)ctx->(gpr|fpr|vr)\[(\d+)\]|ctx->(xer|ctr|cr)\b')
LAB=re.compile(r'^loc_([0-9A-F]+):$')
GO=re.compile(r'^goto loc_([0-9A-F]+);$')
IFGO=re.compile(r'^if \((.*)\) goto loc_([0-9A-F]+);$')
TAIL=re.compile(r'^\{ g_trampoline_fn = \(void\(\*\)\(void\*\)\)func_([0-9A-F]{8}); return; \}$')
IFTAIL=re.compile(r'^if \((.*)\) \{ g_trampoline_fn = \(void\(\*\)\(void\*\)\)func_([0-9A-F]{8}); return; \}$')
IFRET=re.compile(r'^if \((.*)\) return;$')
CALL=re.compile(r'^ctx->lr = (0x[0-9A-F]+); func_([0-9A-F]{8})\(ctx\); DRAIN_TRAMPOLINE\(ctx\);$')
ICALL=re.compile(r'^ctx->lr = (0x[0-9A-F]+); ps3_indirect_call\(ctx\); DRAIN_TRAMPOLINE\(ctx\);$')
CMP=re.compile(r'^\{ (int64_t|uint64_t|double) a = (.*?); \1 b = (.*?); uint32_t cr_val = (?:\(\(a < b\) \? 8 : \(a > b\) \? 4 : 2\) \| \(\(ctx->xer >> 31\) & 1u\)|\(a != a \|\| b != b\) \? 1 : \(a < b\) \? 8 : \(a > b\) \? 4 : 2); ctx->cr = \(ctx->cr & ~\(0xFu << (\d+)\)\) \| \(cr_val << \4\); \}$')
SC=re.compile(r'^(\{ uint64_t ea = .*?; int _sc = .*?; )ctx->cr = \(ctx->cr & ~\(0xFu << 28\)\) \| \(_sc \? \(2u << 28\) : 0u\) \| \(\(ctx->xer >> 31\) << 28\);(.*)$')
CRUSE=re.compile(r'\(\(ctx->cr >> (\d+)\) & 1\)')
FREE=re.compile(r'\bctx\b(?!->)')
CS=re.compile(r'^uint64_t _cs_(\d+) = ctx->gpr\[(\d+)\];$')
CSV=re.compile(r'^uint64_t _cs_(\d+) = (vm_read64\(.*\));$')
CSR=re.compile(r'^ctx->gpr\[(\d+)\] = _cs_(\d+);$')
R1=re.compile(r'^ctx->gpr\[1\] = ctx->gpr\[1\] \+ \(int64_t\)\((-?0x[0-9A-F]+)\);$')
R1P=re.compile(r'ctx->gpr\[1\] \+= (-?0x[0-9A-F]+);$')
_eff={}
def bit(m):
    k=m[2]
    if k: return (GP if k=='gpr' else FP if k=='fpr' else VR)+int(m[3])
    return {'xer':XER,'ctr':CTR,'cr':-1}[m[4]]
def crmask(l):
    """(use, full def) of CR fields of a line that names ctx->cr."""
    use=d=0
    t=l
    for m in CRUSE.finditer(l): use|=1<<(CRB+7-int(m[1])//4)
    t=CRUSE.sub('',t)
    m=re.search(r'ctx->cr = \(ctx->cr & ~\(0xFu << \(?(\d+)(?: - (\d+))?\)?\)\) \| (.*)$',t)
    if m:
        s=int(m[1])-(int(m[2]) if m[2] else 0)
        if m[2] is None: d|=1<<(CRB+7-s//4)
        rest=m[3]
        t=t[:m.start()]+rest
        if m[2] is not None: return use|CRALL,0   # single-bit logic: leave it alone
    else:
        m=re.search(r'ctx->cr = \(ctx->cr & (~?)(0x[0-9A-Fa-f]+)u?\) \| (.*)$',t)
        if m:
            k=int(m[2],16); k=(~k if m[1] else k)&0xffffffff      # kept bits
            for f in range(8):
                if not (k>>(28-4*f))&0xf: d|=1<<(CRB+f)
            t=t[:m.start()]+m[3]
    m=re.search(r'ctx->cr & (0x[0-9A-Fa-f]+)',t)
    if m:
        k=int(m[1],16)
        for f in range(8):
            if (k>>(28-4*f))&0xf: use|=1<<(CRB+f)
        t=t.replace(m[0],'')
    if 'ctx->cr' in re.sub(r'ctx->cr\w','',t) and re.search(r'ctx->cr\b',t): use|=CRALL
    return use,d
XZ=re.compile(r'^\{ uint64_t\* d ?= ?\(uint64_t\*\)&ctx->vr\[(\d+)\]; uint64_t\* a ?= ?\(uint64_t\*\)&ctx->vr\[(\d+)\]; uint64_t\* b ?= ?\(uint64_t\*\)&ctx->vr\[\2\]; d\[0\] ?= ?a\[0\] ?\^ ?b\[0\]; d\[1\] ?= ?a\[1\] ?\^ ?b\[1\]; \}$')
VD=re.compile(r'(?:vmx_(?:vmaddfp|vnmsubfp|vaddfp|vsubfp|vperm|vsldoi|lvlx|lvrx|vmaxfp|vminfp|vrefp|vrsqrtefp|vslw|vcmpeqfp|vcmpgtfp|vcmpgefp)\(|vm_raw_ld16\(|\* ?d ?= ?\(uint(?:32|64)_t\*\)|memset\(|ppu_vstu4\()$')
VD0=re.compile(r'(?:vm_raw_ld16\(|memset\()$')
VW=re.compile(r'vmx_\w+\($')
VX=re.compile(r'vmx_\w+\([^()]*, $')
VS=re.compile(r'(?:vm_raw_st16\(ea, |\(const uint8_t\*\)|\* ?[abc] ?= ?\(uint(?:32|64)_t\*\)|uint32_t val = \(\(uint32_t\*\))$')
WR=re.compile(r'^\s*(=(?!=)|\+=|-=|\|=|&=|\^=)')
def eff(l):
    """(use, def, maywrite): registers a plain line reads, surely writes, may write."""
    e=_eff.get(l)
    if e is not None: return e
    u=d=w=0
    if 'ctx->cr' in l:
        cu,cd=crmask(l); u|=cu; d|=cd; w|=cd
    cond=l.startswith('if (') or ' if (' in l
    seen=0; dpos={}
    zx=XZ.match(l)      # vxor v,x,x: zero, x is not read
    if zx: r=(u,d|1<<(VR+int(zx[1])),w|1<<(VR+int(zx[1]))); _eff[l]=r; return r
    for m in REG.finditer(l):
        b=bit(m)
        if b<0: continue
        B=1<<b
        if d&B and b in dpos and ';' in l[dpos[b]:m.start()] and not WR.match(l[m.end():]): continue
        if m[2]=='vr':
            pre=l[:m.start()]
            if VD.search(pre):
                if VD0.search(pre): dpos[b]=m.end()
                d|=B; w|=B
            elif VS.search(pre) or VX.search(pre): u|=B
            elif VW.search(pre): w|=B; u|=B
            else: u|=B; w|=B
            continue
        if m[1] or (m[4] and l[m.start()-1:m.start()]=='&'):
            pre=l[:m.start()]
            # address taken: memcpy's destination (8 bytes) and vector destinations are writes
            if m[2]=='fpr' and pre.endswith('memcpy(') and re.match(r', &\w+, 8\)',l[m.end():]): d|=B; w|=B
            elif m[2]=='fpr' and re.search(r'memcpy\(&\w+, $',pre): u|=B
            else: u|=B; w|=B
        else:
            k=WR.match(l[m.end():])
            if l[m.start()-2:m.start()] in('--','++'): u|=B; w|=B; d|=B
            elif k:
                w|=B
                if k[1]!='=': u|=B
                if not cond:
                    if not d&B: dpos[b]=m.end()
                    d|=B
            else: u|=B
        seen|=B
    e=_eff[l]=(u,d&~0,w)
    return e
class Fn:
    __slots__=('a','lines','blocks','opaque','wr','first','file','raw')
P,GOTO,COND,CTAIL,TL,CRET,RET,KALL,IC,OPQ,ITAIL,HL,SY,SW=range(14)
SWT=re.compile(r'^switch \(\(uint32_t\)ctx->ctr\) \{ (.*) default: ps3_indirect_call\(ctx\); return; \}(?: return;)?$')
SWC=re.compile(r'case (0x[0-9A-Fa-f]+)u: ?(?:goto loc_([0-9A-F]+);|\{ g_trampoline_fn = \(void\(\*\)\(void\*\)\)func_([0-9A-F]{8}); return; \})\s*')
def swparse(l):
    m=SWT.match(l)
    if not m: return None
    r=[]; pos=0; b=m[1].rstrip()+' '
    for c in SWC.finditer(b):
        if c.start()!=pos: return None
        pos=c.end(); r.append((c[1],c[2],int(c[3],16) if c[3] else None))
    return r if pos==len(b) and r else None
HLEMOD=ALL&~NVG&~NVF&~NVV
def parse(a,lines,opaque=False):
    f=Fn(); f.a=a; f.opaque=opaque
    lines=[x.strip() for x in lines]
    # leading _cs_ copies stay first
    f.lines=lines
    n=len(lines); blocks=[]; lab={}; start=0
    def close(i,kind,arg=None):  # block is lines[start:i], terminator line index i or None
        nonlocal start
        blocks.append([start,i,kind,arg,None]); 
    i=0
    while i<n:
        l=lines[i]
        m=LAB.match(l)
        if m:
            if i>start: blocks.append([start,i,P,None,None])
            start=i; lab[m[1]]=len(blocks); 
            i+=1; continue
        k=None
        c0=l[:3]
        if c0=='ctx' and l.startswith('ctx->lr = 0x'):
            m=CALL.match(l)
            if m: k=(KALL,int(m[2],16))
            elif ICALL.match(l): k=(IC,None)
            elif FREE.search(l): k=(OPQ,None)
        elif c0=='got':
            m=GO.match(l)
            if m: k=(GOTO,m[1])
        elif c0=='if ':
            m=IFGO.match(l)
            if m: k=(COND,m[2])
            else:
                m=IFTAIL.match(l)
                if m: k=(CTAIL,int(m[2],16))
                elif IFRET.match(l): k=(CRET,None)
                elif FREE.search(l): k=(OPQ,None)
        elif l=='return;': k=(RET,None)
        elif c0=='swi':
            r=swparse(l)
            if r: k=(SW,r)
        elif c0=='ps3' and HLE.match(l): k=(HL,None)
        elif c0=='lv2' and SYS.match(l): k=(SY,None)
        elif c0=='{ g':
            m=TAIL.match(l)
            if m: k=(TL,int(m[1],16))
        if k is None and FREE.search(l): k=(ITAIL,None) if l.endswith('return;') or 'return;' in l else (OPQ,None)
        elif k is None and ('return;' in l or 'goto ' in l): k=(ITAIL,None) if 'goto' not in l else (OPQ,'goto')
        if k:
            blocks.append([start,i,k[0],k[1],None]); start=i+1
        i+=1
    if start<n: blocks.append([start,n,P,None,None])
    f.blocks=blocks
    nb=len(blocks)
    f.first=lab
    for b,B in enumerate(blocks):
        k=B[2]; nx=(b+1,) if b+1<nb else ()
        if k in (P,KALL,IC,CRET,CTAIL,OPQ,SY): B[4]=nx
        elif k==GOTO: B[4]=(lab[B[3]],) if B[3] in lab else None
        elif k==COND: B[4]=(nx+(lab[B[3]],)) if B[3] in lab else None
        elif k==SW:
            B[4]=None if any(x[1] and x[1] not in lab for x in B[3]) else tuple(dict.fromkeys(lab[x[1]] for x in B[3] if x[1]))
        else: B[4]=()
        if B[4] is None: f.opaque=True; B[4]=()
    if any(b[2]==OPQ and b[3]=='goto' for b in blocks): f.opaque=True
    return f
# ---------------------------------------------------------------- CR: compares become locals
def crpass(f):
    """Branches on a field every reaching compare of which is of one kind test that compare's operands. Dead CR writes
    are dropped later, in emit(). Returns the locals to declare."""
    L=f.lines; B=f.blocks; nb=len(B)
    if not any('ctx->cr' in l for l in L): return []
    # kind per field: 0 unvisited, else string; '?' unknown
    ent=[None]*nb; ent[0]=('?',)*8
    info={}
    def xfer(st,b,rec=None):
        s=list(st); a,z,k,arg,_=B[b]
        rng=range(a,min(z+1,len(L))) if k!=P else range(a,z)
        for i in rng:
            l=L[i]
            if 'ctx->cr' in l:
                if rec is not None and '((ctx->cr >> ' in l: rec[i]=tuple(s)
                m=CMP.match(l)
                if m: s[7-int(m[4])//4]=m[1][0]; continue
                m=SC.match(l)
                if m: s[0]='q'; continue
                u,d=crmask(l)
                if re.search(r'ctx->cr = ',l):
                    if d:
                        for x in range(8):
                            if d>>(CRB+x)&1: s[x]='?'
                    else: s=['?']*8
        if k in (KALL,IC,OPQ,SY): s=['?']*8
        return tuple(s)
    work=[0]
    while work:
        b=work.pop(); o=xfer(ent[b],b)
        for t in B[b][4]:
            e=ent[t]
            n=o if e is None else tuple(x if x==y else '?' for x,y in zip(e,o))
            if n!=e: ent[t]=n; work.append(t)
    rec={}
    for b in range(nb):
        if ent[b] is not None: xfer(ent[b],b,rec)
    used=set()
    for i,s in rec.items():
        def sub(m):
            n=int(m[1]); fld=7-n//4; k=s[fld]; bt=n&3
            if k=='?' : return m[0]
            v='c%s%d'%(k,fld)
            if k=='q':
                if bt==1: used.add((k,fld)); return '(%s)'%v
                if bt in(2,3): return '(0)'
                return m[0]
            if bt==0:
                if k!='d': return m[0]
                used.add((k,fld)); return '(%sa != %sa || %sb != %sb)'%(v,v,v,v)
            used.add((k,fld))
            return '(%sa %s %sb)'%(v,{3:'<',2:'>',1:'=='}[bt],v)
        L[i]=CRUSE.sub(sub,L[i])
    dec=[]
    T={'i':'int64_t','u':'uint64_t','d':'double'}
    for k,fl in sorted(used): dec.append('int cq%d;'%fl if k=='q' else '%s c%s%da, c%s%db;'%(T[k],k,fl,k,fl))
    f.raw=used
    return dec

# ---------------------------------------------------------------- effects of blocks
def blockeff(f):
    """per block: (use, def, wr) of its lines (terminator's condition included)"""
    out=[]
    for a,z,k,arg,_ in f.blocks:
        u=d=w=0
        for i in range(a,z if k==P else z+1):
            if k in(KALL,IC,OPQ,ITAIL,HL,SY) and i==z: break
            l=f.lines[i]
            if 'ctx->' not in l: continue
            x,y,q=eff(l); u|=x&~d; d|=y; w|=q
        out.append((u,d,w))
    return out
class Prog: pass
BAD=-10**9
def events(f,csok):
    """per block, in order: (registers that may change, known restores of the entry value, change of r1 or None)"""
    out=[]; L=f.lines
    for s,z,k,arg,_ in f.blocks:
        ev=[]; ch=0; kill=0; dl=0
        for i in range(s,z if k==P else z+1):
            if k in(KALL,IC,OPQ,ITAIL,HL,SY) and i==z: break
            l=L[i]
            if 'ctx->' not in l: continue
            w=eff(l)[2]
            if not w: continue
            if w&2:
                m=R1.match(l) or R1P.search(l)
                if m and dl!=BAD: dl+=int(m[1],16)
                else: dl=BAD
                w&=~2
            m=CSR.match(l)
            if m and m[1]==m[2] and csok>>int(m[1])&1:
                b=1<<int(m[1]); kill|=b; ch&=~b; continue
            ch|=w; kill&=~w
        out.append((ch,kill,dl))
    return out
class Sum:
    """What the whole-program part needs of one function: no text."""
    __slots__=('opaque','blocks','be','ev','hook')
def summary(f):
    r=Sum(); r.opaque=f.opaque; r.blocks=[(b[2],b[3],b[4]) for b in f.blocks]; r.be=blockeff(f); r.hook=False
    k=0
    for l in f.lines[:40]:
        if l.startswith('uint64_t _cs_'):
            m=CS.match(l)
            if m and m[1]==m[2]: k|=1<<int(m[1])
        else: break
    r.ev=events(f,k)
    return r
def live_(B,e,p,callref,exitset,tailset):
    """Registers read later, at the top of each block. B: (kind, argument, successors) per block."""
    nb=len(B); lin=[0]*nb; W=list(range(nb)); inw=[True]*nb
    while W:
        b=W.pop(); inw[b]=False; k,arg,suc=B[b]; o=0
        for t in suc: o|=lin[t]
        if k==KALL: o|=callref.get(arg,ALL)
        elif k==IC: o=INDREF|(o&INDKEEP)
        elif k==OPQ: o=ALL
        elif k==ITAIL: o=ALL
        elif k==HL: o=HLEREF|exitset
        elif k==SY: o|=HLEREF
        elif k==RET: o=exitset
        elif k==CRET: o|=exitset
        elif k in(TL,CTAIL): o|=tailset.get(arg,ALL)
        elif k==SW:
            o|=INDREF|exitset
            for x in arg:
                if x[2] is not None: o|=tailset.get(x[2],ALL)
        u,d,w=e[b]; n=u|(o&~d)
        if n!=lin[b]:
            lin[b]=n
            for x in p[b]:
                if not inw[x]: inw[x]=True; W.append(x)
    return lin
def analyse(F,log=print):
    """F: {addr: Sum}. Fills ref, mod, retl, livein (see the head of the file)."""
    Pz=Prog(); be={a:f.be for a,f in F.items()}
    ref={a:(ALL if f.opaque or f.hook else 0) for a,f in F.items()}
    mod={a:(ALL if f.opaque or f.hook else 0) for a,f in F.items()}
    callers=collections.defaultdict(set)
    for a,f in F.items():
        for b in f.blocks:
            if b[0] in(KALL,CTAIL,TL): callers[b[1]].add(a)
            elif b[0]==SW:
                for x in b[1]:
                    if x[2] is not None: callers[x[2]].add(a)
    preds={}
    for a,f in F.items():
        p=[[] for _ in f.blocks]
        for i,b in enumerate(f.blocks):
            for t in b[2]: p[t].append(i)
        preds[a]=p
    Pz.preds=preds
    # MOD: registers whose value at an exit may differ from the entry value. Non-volatile ones proven restored drop out.
    r1d={a:0 for a in F}     # exit delta of r1 (optimistic 0..), None = unknown
    RD={}                    # exit delta, absent = not known yet
    def modrun(a):
        f=F[a]; nb=len(f.blocks); EV=f.ev
        ent=[None]*nb; ent[0]=(0,0)       # (changed mask, r1 delta)
        ex=None; res=0; W=[0]
        while W:
            b=W.pop(); ch,dl=ent[b]; k,arg,suc=f.blocks[b]
            c_,k_,d_=EV[b]
            ch=ch&~k_|c_; dl=BAD if dl==BAD or d_==BAD else dl+d_
            def exit_(c,d):
                nonlocal res,ex
                res|=c
                if ex is None: ex=d
                elif ex!=d: ex=BAD
            if k==KALL:
                g=arg
                if g in F:
                    if g in RD or F[g].opaque:
                        ch|=mod[g]&~2; dl= BAD if F[g].opaque or RD[g]==BAD or dl==BAD else dl+RD[g]
                    else: ch|=mod[g]&~2; suc=()      # callee not evaluated yet: come back
                else: ch=ALL; dl=BAD
            elif k==IC: ch|=INDMOD; dl=dl if not (INDMOD&2) else BAD
            elif k==OPQ: ch=ALL; dl=BAD
            elif k==ITAIL: exit_(ALL,BAD)
            elif k==HL: exit_(ch|HLEMOD,dl)
            elif k==SY: ch|=HLEMOD
            elif k in(RET,CRET): exit_(ch,dl)
            if k==SW: exit_(ALL,BAD)      # the default case leaves for an unknown function
            if k in(TL,CTAIL):
                g=arg
                if g not in F or F[g].opaque: exit_(ALL,BAD)
                elif g in RD: exit_(ch|mod[g]&~2, BAD if dl==BAD or RD[g]==BAD else dl+RD[g])
                else: res|=ch|mod[g]&~2
            for t in suc:
                e=ent[t]
                n=(ch,dl) if e is None else (e[0]|ch, e[1] if e[1]==dl else BAD)
                if n!=e: ent[t]=n; W.append(t)
        return res,ex
    INDMOD=ALL&~2            # r1 comes back from a bctrl (checked below)
    t0=time.time(); q=collections.deque(F); inq=set(F); it=0
    while q:
        a=q.popleft(); inq.discard(a); f=F[a]
        if f.opaque: continue
        if f.hook:                       # the wrapper leaves r1 where the function inside does
            d=RD.get(a|1)
            if d is not None and RD.get(a)!=d:
                RD[a]=d; q.extend(c for c in callers[a] if c not in inq); inq.update(callers[a])
            continue
        it+=1; m,d=modrun(a)
        if d is not None and d==-10**9: m|=2
        elif d: m|=2
        ch=False
        if m|mod[a]!=mod[a]: mod[a]|=m; ch=True
        if d is not None and RD.get(a,None)!=d:
            if a in RD and RD[a]!=d: d=-10**9; mod[a]|=2
            if RD.get(a)!=d: RD[a]=d; ch=True
        if ch:
            for c in ((a&~1,) if a&1 else callers[a]):
                if c not in inq: q.append(c); inq.add(c)
    log('mod: %d runs %.1f s'%(it,time.time()-t0))
    Pz.mod=mod; Pz.RD=RD
    # REF: upward exposed reads. LIVEIN: the same with what the caller reads after the return.
    def live(a,callref,exitset,tailset): return live_(F[a].blocks,be[a],preds[a],callref,exitset,tailset)
    t0=time.time(); q=collections.deque(F); inq=set(F); it=0
    while q:
        a=q.popleft(); inq.discard(a)
        if F[a].opaque or F[a].hook: continue
        it+=1; r=live(a,ref,0,ref)[0]
        if r!=ref[a]:
            ref[a]=r
            for c in callers[a]:
                if c not in inq: q.append(c); inq.add(c)
    log('ref: %d runs %.1f s'%(it,time.time()-t0)); Pz.ref=ref
    # RETLIVE: what callers read of a function's registers after it returned
    retl={a:(ALL if F[a].hook or a&1 else RETB|NV) for a in F}; livein={a:(ALL if F[a].opaque or F[a].hook else 0) for a in F}
    indret=RETB|NV
    t0=time.time(); it=0; q=collections.deque(F); inq=set(F); tails=collections.defaultdict(set)
    for a,f in F.items():
        for b in f.blocks:
            if b[0] in(CTAIL,TL): tails[b[1]].add(a)
            elif b[0]==SW:
                for x in b[1]:
                    if x[2] is not None: tails[x[2]].add(a)
    odd=collections.Counter(); inds=0
    while q:
        a=q.popleft(); inq.discard(a)
        if F[a].opaque or F[a].hook: continue
        it+=1; f=F[a]; lin=live(a,ref,retl[a],livein)
        if lin[0]!=livein[a]:
            livein[a]=lin[0]
            for c in tails[a]:
                if c not in inq: q.append(c); inq.add(c)
        for b,bl in enumerate(f.blocks):
            k=bl[0]
            if k==KALL or k==IC:
                o=0
                for t in bl[2]: o|=lin[t]
                if k==IC: inds|=o; continue
                g=bl[1]
                if g in F and o&~retl[g]:
                    x=o&~retl[g]&(mod[g]|0)      # only what the callee may have changed matters
                    if x:
                        odd[x]+=1; retl[g]|=x
                        if g not in inq: q.append(g); inq.add(g)
            elif k in(TL,CTAIL,SW):
                for g in ([x[2] for x in bl[1] if x[2] is not None] if k==SW else [bl[1]]):
                    if g in F and retl[a]&~retl[g]:
                        retl[g]|=retl[a]
                        if g not in inq: q.append(g); inq.add(g)
    log('retlive: %d runs %.1f s, odd %d, after bctrl beyond ABI: %s'%(it,time.time()-t0,sum(odd.values()),names(inds&~(RETB|NV))))
    Pz.retl=retl; Pz.livein=livein; Pz.inds=inds
    return Pz
def names(m):
    r=[]
    for i in range(106):
        if m>>i&1: r.append('r%d'%i if i<32 else 'f%d'%(i-32) if i<64 else 'v%d'%(i-64) if i<96 else 'cr%d'%(i-96) if i<104 else {104:'xer',105:'ctr'}[i])
    return ' '.join(r)

RN=re.compile(r'ctx->(gpr|fpr|vr)\[(\d+)\]|ctx->(xer|ctr)\b')
def nm(b): return '_r%d'%b if b<32 else '_f%d'%(b-32) if b<64 else '_v%d'%(b-64) if b<96 else '_xer' if b==XER else '_ctr'
def cx(b): return 'ctx->gpr[%d]'%b if b<32 else 'ctx->fpr[%d]'%(b-32) if b<64 else 'ctx->vr[%d]'%(b-64) if b<96 else 'ctx->xer' if b==XER else 'ctx->ctr'
def ty(b): return 'uint64_t' if b<32 or b==CTR else 'double' if b<64 else VT if b<96 else 'uint32_t'
def bits(m):
    while m:
        x=m&-m; yield x.bit_length()-1; m^=x
_ren={}
VT='alignas(16) ppu_vr'
def ren(l):
    r=_ren.get(l)
    if r is None:
        z=XZ.match(l)
        if z: r=_ren[l]='memset(&_v%s, 0, 16);'%z[1]; return r
        r=_ren[l]=RN.sub(lambda m: ({'gpr':'_r','fpr':'_f','vr':'_v'}[m[1]]+m[2]) if m[1] else '_'+m[3],l)
    return r
def flush(m): return ' '.join('%s = %s;'%(cx(b),nm(b)) for b in bits(m))
def fetch(m): return ' '.join('%s = %s;'%(nm(b),cx(b)) for b in bits(m))
def emit(f,Z,crdec,tail=True):
    """New body lines of f."""
    a=f.a; B=f.blocks; nb=len(B); L=f.lines; e=blockeff(f); ref=Z.ref; mod=Z.mod
    p=[[] for _ in B]
    for i,b in enumerate(B):
        for t in b[4]: p[t].append(i)
    fin=f.wr  # crpass result: locals to declare
    # may-dirty: local differs from ctx
    din=[None]*nb; din[0]=0; W=[0]; dex=[0]*nb
    while W:
        b=W.pop(); k=B[b][2]; d=(din[b]|e[b][2])&LOCAL; dex[b]=d
        if k==KALL: g=B[b][3]; o=d&~(ref.get(g,ALL)|NV|mod.get(g,ALL))
        elif k==IC: o=0
        elif k==OPQ: o=0
        elif k==SY: o=d&~(HLEREF|HLEMOD)
        else: o=d
        for t in B[b][4]:
            n=o if din[t] is None else din[t]|o
            if n!=din[t]: din[t]=n; W.append(t)
    for b in range(nb):
        if din[b] is None: din[b]=0; dex[b]=e[b][2]&LOCAL
    retl=Z.retl[a]; livein=Z.livein
    full=live_([(b[2],b[3],b[4]) for b in B],e,p,ref,retl,livein)
    lin=[0]*nb; fl=[0]*nb; W=list(range(nb)); inw=[True]*nb
    while W:
        b=W.pop(); inw[b]=False; s,z,k,arg,suc=B[b]; o=0; fo=0
        for t in suc: o|=lin[t]; fo|=full[t]
        D=dex[b]
        if k==KALL:
            m=mod.get(arg,ALL); x=D&(ref.get(arg,ALL)|NV|(m&(o|fo))); fl[b]=x; o=x|(o&~m)
        elif k==IC: x=D&(INDREF|NV); fl[b]=x; o=x                # every register may come back changed
        elif k==OPQ: fl[b]=D; o=D
        elif k==SY: x=D&(HLEREF|NV|(HLEMOD&(o|fo))); fl[b]=x; o=x|(o&~HLEMOD)
        elif k==HL: x=D&(HLEREF|NV|retl); fl[b]=x; o=x
        elif k==ITAIL: fl[b]=D; o=D
        elif k in(RET,CRET): x=D&(retl|NV); fl[b]=x; o|=x
        elif k in(TL,CTAIL): x=D&(livein.get(arg,ALL)|NV); fl[b]=x; o|=x
        elif k==SW:
            fl[b]=D; o|=D                # a target outside the table: everything is written back
        u,d,w=e[b]; n=(u&LOCAL)|(o&~d)
        if n!=lin[b]:
            lin[b]=n
            for x in p[b]:
                if not inw[x]: inw[x]=True; W.append(x)
    # CR: a field write nothing reads is dropped
    crl=full
    used=set(f.raw) if f.raw else set()
    allr=0; out=[]
    for b in range(nb): allr|=e[b][0]|e[b][2]|lin[b]
    lab={}
    for x,i in f.first.items(): lab.setdefault(i,x)
    for b in range(nb):
        s,z,k,arg,suc=B[b]
        # CR liveness inside the block, backwards
        o=0
        for t in suc: o|=crl[t]
        if k==KALL: o|=ref.get(arg,ALL)
        elif k==IC: o|=INDREF
        elif k in(OPQ,ITAIL): o=ALL
        elif k==HL: o|=HLEREF|retl
        elif k==SY: o|=HLEREF
        elif k==RET: o=retl
        elif k==CRET: o|=retl
        elif k in(TL,CTAIL): o|=livein.get(arg,ALL)
        elif k==SW:
            o|=INDREF|retl
            for y in arg:
                if y[2] is not None: o|=livein.get(y[2],ALL)
        end=z if k in(P,KALL,IC,OPQ,ITAIL,HL,SY) else z+1
        new=[]
        if end==z+1:
            x,y,q=eff(L[z]); o=x|(o&~y)
        for i in range(z-1,s-1,-1):
            l=L[i]
            if 'ctx->' in l:
                x,y,q=eff(l)
                if 'ctx->cr = ' in l:
                    m=CMP.match(l)
                    if m:
                        fld=7-int(m[4])//4; k0=m[1][0]; keep=o>>(CRB+fld)&1; o=x|(o&~y)
                        r=''
                        if (k0,fld) in used: r='c%s%da = %s; c%s%db = %s;'%(k0,fld,ren(m[2]),k0,fld,ren(m[3]))
                        if keep: r+=(' ' if r else '')+ren(l)
                        if r: new.append(r)
                        continue
                    m=SC.match(l)
                    if m:
                        keep=o>>CRB&1; o=x|(o&~y); r=ren(m[1])
                        if ('q',0) in used: r+='cq0 = _sc; '
                        if keep: r+='ctx->cr = (ctx->cr & ~(0xFu << 28)) | (_sc ? (2u << 28) : 0u) | ((_xer >> 31) << 28);'
                        new.append(r+ren(m[2])); continue
                    if y and not (q&~CRALL) and not (y&o) and l.count('ctx->cr = ')==1 and l.startswith('ctx->cr = '): 
                        continue
                o=x|(o&~y); new.append(ren(l))
            else: new.append(l)
        new.reverse(); out+=new
        F_=flush(fl[b])
        t=L[z] if k!=P else ''
        if k==P: pass
        elif k==GOTO:
            if suc[0]<=b: out.append('PPU_BACK;')
            out.append(t)
        elif k==COND:
            if any(x<=b for x in suc): out.append('PPU_BACK;')
            out.append(ren(t))
        elif k==SW:
            if any(x<=b for x in suc) or any(y[2] is not None and y[2]<=a for y in arg): out.append('PPU_BACK;')
            r='switch ((uint32_t)_ctr) { '
            for v,g,h_ in arg:
                r+='case %su: '%v+('goto loc_%s; '%g if g else '{ %s [[clang::musttail]] return func_%08X(ctx); } '%(flush(dex[b]&(livein.get(h_,ALL)|NV)),h_))
            out.append(r+'default: { %s PPU_ITAIL(ctx); } }'%flush(dex[b]))
        elif k in(KALL,IC,SY,OPQ):
            if F_: out.append(F_)
            out.append(t.replace(' DRAIN_TRAMPOLINE(ctx);','') if tail else t)
            m={KALL:mod.get(arg,ALL),IC:ALL,SY:HLEMOD,OPQ:ALL}[k]; ln=0
            for q in suc: ln|=lin[q]
            r=fetch(m&ln&LOCAL)
            if r: out.append(r)
        elif k==RET:
            if F_: out.append(F_)
            out.append(t)
        elif k in(HL,ITAIL):
            if F_: out.append(F_)
            out.append(t)
        elif k==CRET: out.append('if (%s) { %s return; }'%(ren(IFRET.match(t)[1]),F_))
        elif k==TL:
            if arg<=a: out.append('PPU_BACK;')
            if F_: out.append(F_)
            out.append('[[clang::musttail]] return func_%08X(ctx);'%arg)
        elif k==CTAIL: out.append(('PPU_BACK; ' if arg<=a else '')+'if (%s) { %s [[clang::musttail]] return func_%08X(ctx); }'%(ren(IFTAIL.match(t)[1]),F_,arg))
    # entry
    h=[]; ld=lin[0]&LOCAL
    # the _cs_ copies come first in the body and are declarations: they stay on top
    for b in bits(allr&LOCAL):
        h.append('%s %s%s;'%(ty(b),nm(b),' = '+cx(b) if ld>>b&1 else ''))
    return h+list(crdec or [])+out

# ---------------------------------------------------------------- files
HERE = os.path.dirname(os.path.abspath(__file__))
FUNC = re.compile(r'^void func_([0-9A-F]{8})(_lifted)?\(ppu_context\* ctx\) \{\n    PPU_MM_SNAP\n(.*?)^\}', re.M | re.S)
JMP = re.compile(r'setjmp|longjmp')


def script(name):
    spec = importlib.util.spec_from_file_location(name, os.path.join(HERE, name + ".py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def jump_routines(gdir):
    """The game's own setjmp and longjmp: what version_addrs.py found, else Europe 01.00's (as setjmp_patch.py)."""
    r = {0x00D00D74, 0x00D00E98}
    try:
        import json
        v = json.load(open(os.path.join(gdir, "..", "analysis", "version.json"), encoding="utf-8"))
        if v.get("setjmp") and v.get("longjmp"):
            r = {int(v["setjmp"], 16), int(v["longjmp"], 16)}
    except (OSError, ValueError):
        pass
    return r


def read_file(path, natives, jumps):
    """(text with its hooks in, {key: Fn}, the hooked addresses). A hooked function's own text has key address | 1."""
    s = open(path, encoding="latin-1", newline="").read()
    if "\r\n" in s:
        s = s.replace("\r\n", "\n")
    if natives:
        s = script("ppu_native_patch").hook_text(s, path, natives)
    fs, hooked = {}, []
    for m in FUNC.finditer(s):
        a = int(m[1], 16)
        f = parse(a, m[3].split("\n")[:-1], a in jumps or bool(JMP.search(m[3])))
        f.raw = None
        f.wr = crpass(f) if not f.opaque else []
        if m[2]:
            hooked.append(a)
            a |= 1
        fs[a] = f
    return s, fs, hooked


PLAIN = [   # what changes in every line of text, rewritten functions and others alike
    (re.compile(r'(\S+) = vm_read32\(ea\); ctx->reserve_addr = \(uint32_t\)ea; ctx->reserve_value = \1;'), r'\1 = ppu_lwarx(ctx, &_mm, ea);'),
    (re.compile(r'(\S+) = vm_read64\(ea\); ctx->reserve_addr = \(uint32_t\)ea; ctx->reserve_value = \1;'), r'\1 = ppu_ldarx(ctx, &_mm, ea);'),
    (re.compile(r'&& ppu_stwcx32\(ea, \(uint32_t\)ctx->reserve_value, '), '&& ppu_sc32(ctx, (uint32_t)ea, '),
    (re.compile(r'&& ppu_stdcx64\(ea, (?:\(uint64_t\))?ctx->reserve_value, '), '&& ppu_sc64(ctx, (uint32_t)ea, '),
    (re.compile(r'(ctx->lr = 0x[0-9A-F]+; )ps3_indirect_call\(ctx\);'), r'\1ppu_icall(ctx);'),
    (re.compile(r'\bps3_indirect_call\(ctx\); return; \}(?: return;)?'), 'PPU_ITAIL(ctx); }'),
    (re.compile(r'\{ g_trampoline_fn = \(void\(\*\)\(void\*\)\)(func_[0-9A-F]{8}); return; \}'), r'{ [[clang::musttail]] return \1(ctx); }'),
    (re.compile(r'^((?:static |extern )?(?:"C" )?void \w*func_[0-9A-F]{8}\w*)\(ppu_context\* ctx\)(?= ?\{|$)', re.M),
     r'\1(ppu_context* __restrict __attribute__((noescape)) ctx)'),
    (re.compile(r'^((?:static |extern )?(?:"C" )?void \w*func_[0-9A-F]{8}\w*)\(ppu_context\* ctx\);', re.M),
     r'\1(ppu_context* __attribute__((noescape)) ctx);'),
]
# setjmp comes back twice and longjmp never does, and neither is handed ctx: the compiler must not take the two promises
# above (nobody else sees ctx) in a function that calls them. The same for the declarations of these functions (header).
JUMPS = re.compile(r'\bsetjmp\(|\bgt5_jmp_\w+\(|\bgt5_orig_func_')
DEFS = re.compile(r'^(void (?:gt5_orig_)?func_[0-9A-F]{8}\w*)\(ppu_context\* __restrict __attribute__\(\(noescape\)\) ctx\)(\s*\{\n.*?^\})', re.M | re.S)
STOP = re.compile(r'g_trampoline_fn = |&& ppu_st[wd]cx|reserve_addr = \(uint32_t\)')


def write_file(path, s, fs, Z, strict, jumps):
    def sub(m):
        f = fs.get(int(m[1], 16) | (1 if m[2] else 0))
        if f is None or f.opaque:
            return m[0]
        return "void func_%s%s(ppu_context* ctx) {\n    PPU_MM_SNAP\n" % (m[1], m[2] or "") + \
            "".join((l if l.endswith(":") else "        " + l) + "\n" for l in emit(f, Z, f.wr)) + "}"
    s = FUNC.sub(sub, s)
    s = s.replace(": return; }", ": return; }")
    i = s.find("#define DRAIN_TRAMPOLINE(ctx) do {")
    if i >= 0:
        s = s[:i] + "#define DRAIN_TRAMPOLINE(ctx) ((void)0)\n" + s[s.index("} while(0)", i) + 10:]
    for r, to in PLAIN:
        s = r.sub(to, s)
    for a in jumps:      # the game's own setjmp and longjmp
        s = s.replace("void func_%08X(ppu_context* __restrict __attribute__((noescape)) ctx)" % a, "void func_%08X(ppu_context* ctx)" % a)
    if JUMPS.search(s):
        s = DEFS.sub(lambda m: "%s(ppu_context* ctx)%s" % (m[1], m[2]) if JUMPS.search(m[0]) else m[0], s)
        s = re.sub(r"^(extern .*\bgt5_orig_func_[0-9A-F]{8})\(ppu_context\* __attribute__\(\(noescape\)\) ctx\);", r"\1(ppu_context* ctx);", s, flags=re.M)
    if strict:       # for the comparison only: a copy of the condition register with the fields a caller may rely on
        s = s.replace("ctx->gpr[12] = ctx->cr;", "ctx->gpr[12] = ctx->cr & 0x00FFF000u;").replace("_r12 = ctx->cr;", "_r12 = ctx->cr & 0x00FFF000u;")
    m = STOP.search(s)
    if m:
        raise SystemExit("ppu_opt: %s: a form this script does not know: %s" % (os.path.basename(path), s[m.start():m.start() + 120]))
    return put(path, s)


def put(path, s):
    """Written only when changed, whole: the build leaves the object of an unchanged file alone."""
    try:
        with open(path, encoding="latin-1", newline="") as f:
            if f.read() == s:
                return 0
    except OSError:
        pass
    with open(path + ".tmp", "w", encoding="latin-1", newline="") as f:
        f.write(s)
    os.replace(path + ".tmp", path)
    return 1


def worker(conn, files, out, natives, jumps, strict):
    try:
        mine = []
        sums, hooks, calls_jumps = {}, [], set()
        for p in files:
            s, fs, h = read_file(p, natives, jumps)
            mine.append((p, s, fs))
            calls_jumps |= {int(m[1], 16) for m in re.finditer(r"\bgt5_orig_func_([0-9A-F]{8})", s)}
            hooks += h
            for a, f in fs.items():
                sums[a] = summary(f)
        _eff.clear()
        conn.send((sums, hooks, calls_jumps))
        del sums
        Z = Prog()
        Z.ref, Z.mod, Z.retl, Z.livein = conn.recv()
        n = 0
        while mine:
            p, s, fs = mine.pop()
            n += write_file(os.path.join(out, os.path.basename(p)), s, fs, Z, strict, jumps)
        conn.send(n)
    except BaseException as e:
        import traceback
        conn.send("ppu_opt: %s\n%s" % (e, traceback.format_exc()))


def got(conn):
    r = conn.recv()
    if isinstance(r, str):
        raise SystemExit(r)
    return r


def header(gdir, out, jumps):
    s = open(os.path.join(gdir, "ppu_recomp.h"), encoding="latin-1", newline="").read().replace("\r\n", "\n")
    i, j = s.find("typedef struct ppu_mm {"), s.find("static inline uint8_t  vm_read8_inl (uint64_t a)")
    if i < 0 or j < i:
        raise SystemExit("ppu_opt: ppu_recomp.h has no ppu_mm accessors: lift the game again")
    s = s[:i] + '#include "ppu_fast.h"   /* in place of the lifter\'s ppu_mm accessors (scripts/ppu_opt.py) */\n' + s[j:]
    s = re.sub(r"^(void func_([0-9A-F]{8}))\(ppu_context\* ctx\);",
               lambda m: m[0] if int(m[2], 16) in jumps else m[1] + "(ppu_context* __attribute__((noescape)) ctx);", s, flags=re.M)
    n = put(os.path.join(out, "ppu_recomp.h"), s)
    t = open(os.path.join(gdir, "ppu_recomp_table.cpp"), encoding="latin-1", newline="").read().replace("\r\n", "\n")
    t += "\n/* ppu_opt.py: says at start-up that this is the rewritten code (ppu_fast_abi.h) */\n" \
         "namespace { struct PpuFastText { PpuFastText() { ppu_fast_text(PPU_POLL_EA); } } s_ppu_fast_text; }\n"
    return n + put(os.path.join(out, "ppu_recomp_table.cpp"), t)


def as_lifted(gdir, out, natives):
    """The game code as the lifter wrote it, hooks in: what is built when this step meets something it does not know."""
    for f in sorted(os.listdir(gdir)):
        if re.fullmatch(r"ppu_recomp(_\d+|_table)?\.(cpp|h)", f):
            s = open(os.path.join(gdir, f), encoding="latin-1", newline="").read().replace("\r\n", "\n")
            if natives and re.fullmatch(r"ppu_recomp_\d+\.cpp", f):
                s = script("ppu_native_patch").hook_text(s, os.path.join(gdir, f), natives)
            put(os.path.join(out, f), s)


def main():
    a = sys.argv[1:]
    opt = {"--natives": "", "--jobs": "0"}
    pos = []
    strict = "--check-mfcr" in a
    a = [x for x in a if x != "--check-mfcr"]
    while a:
        x = a.pop(0)
        if x in opt:
            opt[x] = a.pop(0)
        else:
            pos.append(x)
    if len(pos) != 2:
        sys.exit(__doc__)
    gdir, out = pos
    os.makedirs(out, exist_ok=True)
    natives = os.path.abspath(opt["--natives"]) if opt["--natives"] else ""
    try:
        rewrite(gdir, out, natives, int(opt["--jobs"]), strict)
    except (Exception, SystemExit) as e:
        if strict or os.environ.get("PPU_OPT_STRICT"):
            raise
        for p in mp.active_children():
            p.terminate()
            p.join()                    # gone before the files are written again
        print("[ppu-opt] %s\n[ppu-opt] The game code is built as it was lifted: everything works, only slower. "
              "Please report this line." % (e or type(e).__name__))
        as_lifted(gdir, out, natives)


def rewrite(gdir, out, natives, jobs, strict):
    t0 = time.time()
    files = [os.path.join(gdir, f) for f in sorted(os.listdir(gdir)) if re.fullmatch(r"ppu_recomp_\d+\.cpp", f)]
    if not files:
        raise SystemExit("ppu_opt: no lifted files in " + gdir)
    n = jobs or min(8, max(1, (os.cpu_count() or 2) - 1))
    n = min(n, len(files))
    files.sort(key=lambda p: -os.path.getsize(p))
    share = [files[i::n] for i in range(n)]
    jumps = jump_routines(gdir)
    procs = []
    for sh in share:
        here, there = mp.Pipe()
        p = mp.Process(target=worker, args=(there, sh, out, natives, jumps, strict), daemon=True)
        p.start()
        there.close()
        procs.append((p, here))
    F, hooks = {}, []
    for p, c in procs:
        sums, h, j = got(c)
        jumps = jumps | j
        F.update(sums)
        hooks += h
    for a in hooks:                      # the wrapper with the old name
        w = Sum()
        w.opaque, w.hook, w.blocks, w.be, w.ev = False, True, [(RET, None, ())], [(0, 0, 0)], [(0, 0, 0)]
        F[a] = w
    t1 = time.time()
    lines = []
    Z = analyse(F, lines.append)
    t2 = time.time()
    for p, c in procs:
        c.send((Z.ref, Z.mod, Z.retl, Z.livein))
    changed = sum(got(c) for p, c in procs) + header(gdir, out, jumps)
    for p, c in procs:
        p.join()
    print("[ppu-opt] %d functions (%d as lifted, %d hooked) in %d files, %d changed: %.0f s (read %.0f, whole game %.0f, write %.0f; %d processes)"
          % (len(F) - len(hooks), sum(f.opaque for f in F.values()), len(hooks), len(files), changed, time.time() - t0, t1 - t0, t2 - t1,
             time.time() - t2, n))
    if os.environ.get("PPU_OPT_LOG"):
        print("\n".join(lines))


if __name__ == "__main__":
    main()
