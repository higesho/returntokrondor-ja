# RTKRES.bin/.000 の画像を読む・作る
import struct,os
import numpy as np
G=os.path.abspath(os.path.join(os.path.dirname(__file__),'..','..'))
b=open(G+'/RTKRES.bin','rb').read(); r=open(G+'/RTKRES.000','rb').read(); B=84050
NE=8109
NAMES=[l.split()[1] for l in open(G+'/RTKRES.h',encoding='latin1') if l.startswith('#define') and '//' in l]
ENT=[struct.unpack_from('<BBII',b,0x1dc+10*i) for i in range(NE)]
ID={}
for i,n in enumerate(NAMES[:NE]): ID.setdefault(n,i)
# 名前表と番号は .h の値で対応させる
VAL={}
for l in open(G+'/RTKRES.h',encoding='latin1'):
    if l.startswith('#define') and '//' in l:
        q=l.split(); VAL[int(q[2])]=(q[1],q[5] if len(q)>5 else q[-1])
def pal(i):
    t,s,o,n=ENT[i]; a=np.frombuffer(b,np.uint8,944,B+o).reshape(-1,4)[:,:3]
    p=np.zeros((256,3),np.uint8); p[10:10+236]=a; return p
def raw(i):
    t,s,o,n=ENT[i]; assert t==1; return r[o:o+n]
def dec(i):
    d=raw(i); w,h,f,x,y,k=struct.unpack_from('<6i',d); assert k==i,(k,i)
    if not f&0x80: return None,(w,h,f,x,y)
    a=np.zeros((h,w),np.uint8); p=24+2*h
    for j in range(h):
        q=0
        while 1:
            c=d[p]; p+=1
            if c==0: break
            if c<=0x7f: a[j,q:q+c]=d[p]; p+=1; q+=c
            else:
                c^=0xff
                if c==0: c=d[p]; p+=1
                a[j,q:q+c]=np.frombuffer(d,np.uint8,c,p); p+=c; q+=c
    return a[::-1],(w,h,f,x,y)
def _lz(d,p,e,bits,out):
    while p<e:
        n=struct.unpack_from('<H',d,p)[0]; p+=2; v=int.from_bytes(d[p:p+n],'big'); tot=n*8; p+=n
        end=(1<<bits)-1; T=[bytes([k]) for k in range(256)]
        q=tot-bits; s=bin(v)[2:].zfill(tot); k=0
        pr=T[int(s[0:bits],2)]; out+=pr; k=bits
        while 1:
            c=int(s[k:k+bits],2); k+=bits
            if c==end: break
            if c<len(T): w=T[c]
            else: w=pr+pr[:1]
            out+=w
            if len(T)<=end-1: T.append(pr+w[:1])
            pr=w
def dec0(i):
    d=raw(i); w,h,f,x,y,k=struct.unpack_from('<6i',d); p=24; out=bytearray()
    while 1:
        t=struct.unpack_from('<H',d,p)[0]; p+=2; n=t&0x1fff; t&=0xe000
        if t==0xe000: break
        if t==0: out+=d[p:p+n]
        else: _lz(d,p,p+n,{0x4000:10,0x6000:11,0x8000:12}[t],out)
        p+=n
    st=(w+3)&~3
    assert len(out) in(st*h,w*h),(len(out),w,h)
    if len(out)!=st*h: st=w
    return np.frombuffer(bytes(out),np.uint8).reshape(h,st)[::-1,:w].copy(),(w,h,f,x,y)
def pix(i):
    a,h=dec(i)
    return dec0(i) if a is None else (a,h)
