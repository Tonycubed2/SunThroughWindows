import struct,sys,os,lz4.frame
def read(path):
    f=open(path,'rb'); h=f.read(36)
    magic,ver,off,aflags,nfold,nfile,lfold,lfile,fflags=struct.unpack('<4sIIIIIIII',h)
    folders=[struct.unpack('<QIIQ',f.read(24)) for _ in range(nfold)]
    out=[]
    for _,cnt,_,_ in folders:
        n=f.read(1)[0]; name=f.read(n)[:-1].decode('cp1252')
        for _ in range(cnt):
            hh,size,o=struct.unpack('<QII',f.read(16)); out.append([name,None,size,o])
    names=f.read(lfile).split(b'\0')
    for i,e in enumerate(out): e[1]=names[i].decode('cp1252')
    return f,aflags,out
def extract(f,aflags,e):
    name,fn,size,o=e
    comp=bool(aflags&4) ^ bool(size&0x40000000); size&=0x3FFFFFFF
    f.seek(o); data=f.read(size)
    if aflags&0x100:
        n=data[0]; data=data[1+n:]
    if comp:
        data=lz4.frame.decompress(data[4:])
    return data
if __name__=='__main__':
    words=sys.argv[2].split(',')
    outdir=sys.argv[3]
    for p in sys.argv[1].split('|'):
        f,af,entries=read(p)
        for e in entries:
            full=(e[0]+'\\'+e[1]).lower()
            if any(w in full for w in words) and not full[-6:-4] in ('_n','_m','_g','_s','_e','_p'):
                d=extract(f,af,e); dst=os.path.join(outdir,full.replace('\\','/'))
                os.makedirs(os.path.dirname(dst),exist_ok=True); open(dst,'wb').write(d); print(full,len(d))
