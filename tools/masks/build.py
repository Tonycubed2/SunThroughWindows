import sys,os,numpy as np
from PIL import Image, ImageFilter
import dds
P={'dlc2thirskwindow01':(0.92,40,5),'farmwindowinterior01':(0.78,20,5),'riftenwindows02':(0.78,20,5),'shipwindow01':(0.9,40,3),
 'swindow01':(0.9,40,3),'swindow02':(0.9,40,3),'swindow03':(0.85,40,3),'swindow04':(0.85,40,3),'whwindow03':(0.85,24,5),
 'whwindow1':(0.8,24,5),'whwindowmaps':(0.8,30,3),'winterholdwindow01':(0.85,30,5),'winterholdwindow02':(0.85,30,5),'wrwindows01':(0.88,40,5)}
# cleaner masks (blur 2, 5-pixel speck removal): the windows with broad bars. The Solitude/ship/Whiterun-map windows
# keep blur 1, 3 pixels: their fine lead lines vanish with blur 2
BLUR2={'wrwindows01','farmwindowinterior01','riftenwindows02','whwindow1','whwindow03','dlc2thirskwindow01','winterholdwindow01','winterholdwindow02'}
import glob
for p in glob.glob('vanilla/textures/**/*.dds',recursive=True):
    name=os.path.basename(p)[:-4]
    if name not in P: continue
    k,div,sp=P[name]
    im=Image.open(p).convert('L'); w0,h0=im.size
    tw=min(1024,w0); th=int(tw*h0/w0); im=im.resize((tw,th),Image.LANCZOS)
    n=tw
    Lb=np.asarray(im.filter(ImageFilter.GaussianBlur(2.0 if name in BLUR2 else 1.0)),float)
    mean=np.asarray(im.filter(ImageFilter.GaussianBlur(max(3,n/div))),float)
    frame=(Lb<k*mean)|(Lb<18)
    f=Image.fromarray((frame*255).astype('uint8'))
    f=f.filter(ImageFilter.MinFilter(sp)).filter(ImageFilter.MaxFilter(sp)).filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.MinFilter(3))
    rel=os.path.relpath(p,'vanilla/textures')
    dst=os.path.join('out/textures/sunthroughwindows',rel); os.makedirs(os.path.dirname(dst),exist_ok=True)
    dds.write(dst,np.asarray(f,float)/255.0)
    print(dst,os.path.getsize(dst))
