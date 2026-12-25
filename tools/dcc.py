"""Diablo II's DCC pictures, read (from Iblis: Scions' tools/dccfix.py, after OpenDiablo2's d2dcc): the packs only need a frame of one."""
import struct
W=[0,1,2,4,6,8,10,12,14,16,20,24,26,28,30,32]
PML=[0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4]
class Bits:
    def __init__(s,d,p): s.d=d; s.p=p
    def copy(s): return Bits(s.d,s.p)
    def r(s,n):
        if not n: return 0
        q=s.p>>3
        v=(int.from_bytes(s.d[q:q+5],'little')>>(s.p&7))&((1<<n)-1)
        s.p+=n
        return v
    def rs(s,n):
        v=s.r(n)
        if n and v&(1<<(n-1)): v-=1<<n
        return v
def cellsizes(total,first):
    if total-first<=1: return [total]
    tmp=total-first-1; n=2+tmp//4
    if tmp%4==0: n-=1
    return [first]+[4]*(n-2)+[total-first-4*(n-2)]
def decode_dir(d,off,fpd):
    b=Bits(d,off*8)
    outsize=b.r(32); comp=b.r(2); wb=[W[b.r(4)] for _ in range(7)]
    fr=[]
    for _ in range(fpd):
        f=dict(v0=b.r(wb[0]),w=b.r(wb[1]),h=b.r(wb[2]),x=b.rs(wb[3]),y=b.rs(wb[4]),opt=b.r(wb[5]),cb=b.r(wb[6]),bu=b.r(1))
        f['L']=f['x']; f['T']=f['y']-f['h']+1
        fr.append(f)
    hdr_end=b.p
    assert sum(f['opt'] for f in fr)==0, 'optional data'
    assert not any(f['bu'] for f in fr), 'bottom-up'
    minx=min(f['L'] for f in fr); miny=min(f['T'] for f in fr)
    BW=max(f['L']+f['w'] for f in fr)-minx; BH=max(f['T']+f['h'] for f in fr)-miny
    ecs=b.r(20) if comp&2 else 0
    pms=b.r(20)
    ets=rps=0
    if comp&1: ets=b.r(20); rps=b.r(20)
    pal=[i for i in range(256) if b.r(1)]
    ec=b.copy(); b.p+=ecs; pm=b.copy(); b.p+=pms; et=b.copy(); b.p+=ets; rp=b.copy(); b.p+=rps; pcd=b.copy()
    HC=1+(BW-1)//4; VC=1+(BH-1)//4
    for f in fr:
        ox=f['L']-minx; oy=f['T']-miny
        cw=cellsizes(f['w'],4-(ox%4)); ch=cellsizes(f['h'],4-(oy%4))
        f['hc']=len(cw); f['vc']=len(ch); cells=[]
        yy=oy
        for y in range(len(ch)):
            xx=ox
            for x in range(len(cw)):
                cells.append((xx,yy,cw[x],ch[y])); xx+=cw[x]
            yy+=ch[y]
        f['cells']=cells
    # fill pixel buffer
    pb=[]; cellbuf=[None]*(HC*VC)
    for fi,f in enumerate(fr):
        ocx=(f['L']-minx)//4; ocy=(f['T']-miny)//4
        for cy in range(f['vc']):
            for cx in range(f['hc']):
                cur=ocx+cx+(cy+ocy)*HC
                if cellbuf[cur] is not None:
                    t=ec.r(1) if ecs>0 else 0
                    if t: continue
                    mask=pm.r(4)
                else: mask=15
                stack=[0,0,0,0]; last=0; n=PML[mask]
                enc=et.r(1) if (n and ets>0) else 0
                dec=0
                for i in range(n):
                    if enc: stack[i]=rp.r(8)
                    else:
                        stack[i]=last; dsp=pcd.r(4); stack[i]+=dsp
                        while dsp==15: dsp=pcd.r(4); stack[i]+=dsp
                    if stack[i]==last: stack[i]=0; break
                    last=stack[i]; dec+=1
                old=cellbuf[cur]; val=[0]*4; ci=dec-1
                for i in range(4):
                    if mask&(1<<i):
                        if ci>=0: val[i]=stack[ci]; ci-=1
                    else: val[i]=old['v'][i]
                e=dict(v=val,f=fi,c=cx+cy*f['hc']); pb.append(e); cellbuf[cur]=e
    for e in pb: e['v']=[pal[i] if i<len(pal) else 0 for i in e['v']]
    # generate frames
    last={}; P=bytearray(BW*BH); k=0; frames=[]
    for fi,f in enumerate(fr):
        FP=bytearray(BW*BH)
        for c,(xo,yo,cw,ch) in enumerate(f['cells']):
            key=(xo//4,yo//4); bc=last.get(key)
            e=pb[k] if k<len(pb) else None
            if e is None or e['f']!=fi or e['c']!=c:
                if bc is None or bc[2]!=cw or bc[3]!=ch:
                    for y in range(ch):
                        for x in range(cw): P[x+xo+(y+yo)*BW]=0
                else:
                    for y in range(ch):
                        for x in range(cw):
                            P[x+xo+(y+yo)*BW]=P[x+bc[0]+(y+bc[1])*BW]
                    for y in range(ch):
                        for x in range(cw): FP[x+xo+(y+yo)*BW]=P[x+xo+(y+yo)*BW]
            else:
                v=e['v']
                if v[0]==v[1]:
                    for y in range(ch):
                        for x in range(cw): P[x+xo+(y+yo)*BW]=v[0]
                else:
                    nb=2 if v[1]!=v[2] else 1
                    for y in range(ch):
                        for x in range(cw): P[x+xo+(y+yo)*BW]=v[pcd.r(nb)]
                for y in range(ch):
                    for x in range(cw): FP[x+xo+(y+yo)*BW]=P[x+xo+(y+yo)*BW]
                k+=1
            last[key]=(xo,yo,cw,ch)
        ox=f['L']-minx; oy=f['T']-miny
        frames.append([bytes(FP[(oy+y)*BW+ox:(oy+y)*BW+ox+f['w']]) for y in range(f['h'])])
    return dict(outsize=outsize,comp=comp,wb=wb,fr=fr,hdr_end=hdr_end,frames=frames,end=pcd.p)


def frame(data, direction, number):
    """one frame -> (w, h, rows of palette indices, None where there is nothing)"""
    per = struct.unpack_from("<I", data, 3)[0]
    got = decode_dir(data, struct.unpack_from("<%dI" % data[2], data, 15)[direction], per)["frames"][number]
    return len(got[0]), len(got), [[v or None for v in row] for row in got]
