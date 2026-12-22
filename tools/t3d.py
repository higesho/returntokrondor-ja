# t3d 書庫: magic,ver,n,名前長, n*(データ位置, 名前位置=この項の先頭からの差), 終わり
import struct
def arc(f):
    d=open(f,'rb').read(); n=struct.unpack_from('<I',d,8)[0]; T=[struct.unpack_from('<II',d,16+8*i) for i in range(n)]
    end=struct.unpack_from('<I',d,16+8*n)[0]; o={}
    for i,(p,q) in enumerate(T):
        a=16+8*i+q; o[d[a:d.index(b'\0',a)].decode('latin1')]=d[p:T[i+1][0] if i+1<n else end]
    return o
