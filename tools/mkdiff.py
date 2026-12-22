# work/jpimg*.pkl → build/RtK_JP/images.bin（変えた画素だけ）
import sys,struct,pickle,glob; sys.path.insert(0,'tools'); import numpy as np
D={}
for f in sorted(glob.glob('work/jpimg*.pkl')): D.update(pickle.load(open(f,'rb')))
def fnv(b):
    h=2166136261
    for c in b: h=((h^c)*16777619)&0xffffffff
    return h
o=bytearray(); n=0
for i in sorted(D):
    new,old=D[i]; h,w=old.shape; a=new[::-1].reshape(-1); b=old[::-1].reshape(-1); df=np.where(a!=b)[0]
    if not len(df): continue
    t=bytearray(); pos=0; k=0
    while k<len(df):
        s=e=int(df[k])
        while k<len(df) and df[k]-e<=4 and df[k]-s<60000: e=int(df[k]); k+=1
        while s-pos>65535: t+=struct.pack('<HH',65535,0); pos+=65535
        seg=bytearray()
        t+=struct.pack('<HH',s-pos,e+1-s)+a[s:e+1].tobytes(); pos=e+1
    o+=struct.pack('<HHHHII',i,w,h,0,fnv(b.tobytes()),len(t))+t; n+=1
open('build/RtK_JP/images.bin','wb').write(b'RKIM'+struct.pack('<I',n)+o); print(n,'枚',len(o),'byte')
