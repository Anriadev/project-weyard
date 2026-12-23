"""lee el banner.bnr terminado y lo pinta con perspectiva"""
import sys,struct,math,numpy as np
sys.path.insert(0,'tools');import portada as B
from PIL import Image
b=open(sys.argv[1],'rb').read();c=B.unlz11(b[0x88:]);u=lambda o:struct.unpack_from('<I',c,o)[0]
assert c[:4]==b'CGFX' and u(12)==len(c) and len(c)<=0x80000;print('cgfx',len(c),'bnr',len(b))
T=0x2d44;data=T+68+u(T+68);tex=np.zeros((256,256,3),np.uint8)
for i,(x,y) in enumerate(B.tiles(256,256)):tex[y,x]=c[data+i*3+2],c[data+i*3+1],c[data+i*3]
S=[]
for i in range(6):
    o=0x218c+0x1c4*i;ix=np.frombuffer(c,'<u2',u(o+0xd0)//2,o+0xd4+u(o+0xd4));v=np.frombuffer(c,'<f4',u(o+0x108)//4,o+0x10c+u(o+0x10c)).reshape(-1,5).astype(float)
    assert ix.max()<len(v);t=v[ix].reshape(-1,3,5)
    if len(t)>1:
        S=t;print('triangulos',len(t),'volumen',round(np.einsum('ij,ij->i',t[:,0,:3],np.cross(t[:,1,:3],t[:,2,:3])).sum()/6,1),'uv',v[:,3:].min(0).round(3),v[:,3:].max(0).round(3))
def draw(yaw,ex=0,W=800,H=480,ss=2):
    W*=ss;H*=ss;img=np.zeros((H,W,3));yy=np.linspace(0,1,H)[:,None,None];img[:]=np.array([226,232,240])*(1-yy)+np.array([176,190,206])*yy
    zb=np.full((H,W),1e9);a=math.radians(yaw);D=46.;F=H/ (2*math.tan(math.radians(15)))
    n=0
    for t in S:
        p=t[:,:3];x=p[:,0]*math.cos(a)+p[:,2]*math.sin(a)-ex;z=D-(p[:,2]*math.cos(a)-p[:,0]*math.sin(a));y=p[:,1]
        sx=W/2+x*F/z;sy=H/2-y*F/z
        ar=(sx[1]-sx[0])*(sy[2]-sy[0])-(sx[2]-sx[0])*(sy[1]-sy[0])
        if ar>=0:continue
        x0,x1=max(int(sx.min()),0),min(int(sx.max())+2,W);y0,y1=max(int(sy.min()),0),min(int(sy.max())+2,H)
        if x0>=x1 or y0>=y1:continue
        X,Y=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5)
        w1=((X-sx[0])*(sy[2]-sy[0])-(sx[2]-sx[0])*(Y-sy[0]))/ar;w2=((sx[1]-sx[0])*(Y-sy[0])-(X-sx[0])*(sy[1]-sy[0]))/ar;w0=1-w1-w2
        m=(w0>=0)&(w1>=0)&(w2>=0);iz=w0/z[0]+w1/z[1]+w2/z[2];Z=1/np.where(m,iz,1)
        m&=Z<zb[y0:y1,x0:x1]
        if not m.any():continue
        U=(w0*t[0,3]/z[0]+w1*t[1,3]/z[1]+w2*t[2,3]/z[2])*Z*256-.5;V=(1-(w0*t[0,4]/z[0]+w1*t[1,4]/z[1]+w2*t[2,4]/z[2])*Z)*256-.5
        U=np.clip(U[m],0,254.99);V=np.clip(V[m],0,254.99);i,j=U.astype(int),V.astype(int);f,g=(U-i)[:,None],(V-j)[:,None]
        q=(tex[j,i]*(1-f)+tex[j,i+1]*f)*(1-g)+(tex[j+1,i]*(1-f)+tex[j+1,i+1]*f)*g
        zb[y0:y1,x0:x1][m]=Z[m];img[y0:y1,x0:x1][m]=q
    return Image.fromarray(img.astype(np.uint8)).resize((W//ss,H//ss),Image.LANCZOS)
o=Image.new('RGB',(1600,960));o.paste(draw(0),(0,0));o.paste(draw(28),(800,0));o.paste(draw(-28),(0,480));o.paste(Image.fromarray(tex).resize((480,480),0),(800,480))
o.paste(draw(0,W=400,H=240),(1290,600));o.save(sys.argv[2])
