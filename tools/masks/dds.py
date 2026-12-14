import struct,numpy as np
def bc1_alpha(a):
    # a: bool array HxW, True = opaque (casts shadow). black colour, 1-bit alpha
    h,w=a.shape; H=(h+3)//4*4; W=(w+3)//4*4
    p=np.zeros((H,W),bool); p[:h,:w]=a
    blocks=p.reshape(H//4,4,W//4,4).transpose(0,2,1,3).reshape(-1,16)
    idx=np.where(blocks,0,3).astype(np.uint32)   # 0 = colour0 (black), 3 = transparent
    shifts=(np.arange(16)*2).astype(np.uint32)
    bits=(idx<<shifts).sum(axis=1).astype(np.uint32)
    out=np.zeros((blocks.shape[0],2),np.uint32); out[:,1]=bits   # colour0 = colour1 = 0 -> 3-colour + transparent mode
    return out.astype('<u4').tobytes()
def write(path,mask):
    # mask: float array 0..1 (1 = frame), square-ish, power of two
    h,w=mask.shape; mips=[]; m=mask
    while True:
        mips.append(bc1_alpha(m>=0.5))
        if m.shape[0]==1 and m.shape[1]==1: break
        hh=max(1,m.shape[0]//2); ww=max(1,m.shape[1]//2)
        m=m[:hh*2,:ww*2].reshape(hh,m.shape[0]//hh,ww,m.shape[1]//ww).mean(axis=(1,3)) if m.shape[0]>1 and m.shape[1]>1 else np.resize(m,(hh,ww))
    linear=max(1,(w+3)//4)*max(1,(h+3)//4)*8
    hdr=struct.pack('<4sIIIIIII44s','DDS '.encode(),124,0x1|0x2|0x4|0x1000|0x20000|0x80000,h,w,linear,0,len(mips),b'\0'*44)
    pf=struct.pack('<II4sIIIII',32,0x4,b'DXT1',0,0,0,0,0)
    caps=struct.pack('<IIIII',0x1000|0x8|0x400000,0,0,0,0)
    open(path,'wb').write(hdr+pf+caps+b''.join(mips))
