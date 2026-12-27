# SPDX-License-Identifier: GPL-3.0-only
import sys, numpy as np
from scipy.io import wavfile
from scipy.signal import stft
from PIL import Image, ImageDraw
rows=[]
for f in sys.argv[2:]:
    sr,x=wavfile.read(f); m=x.mean(1)/32768
    fr,t,Z=stft(m,sr,nperseg=4096,noverlap=4096-1764)
    lf=np.geomspace(30,16000,150); idx=np.searchsorted(fr,lf); D=20*np.log10(np.abs(Z[idx])+1e-6)+np.log2(lf/30)[:,None]*2.2
    D=np.clip((D+85)/65,0,1)[::-1]; W=1400; n=D.shape[1]; D=D[:,(np.arange(W)*n//W)]
    c=np.stack([np.clip(D*2.2-.5,0,1),np.clip(D*2-1,0,1),np.clip(np.sin(D*3.1),0,1)*.7+D**4*.3],-1)
    im=Image.fromarray((c*255).astype(np.uint8)); ImageDraw.Draw(im).text((4,2),f.split('/')[-1],fill=(255,255,255)); rows.append(im)
o=Image.new('RGB',(1400,154*len(rows)))
for i,r in enumerate(rows): o.paste(r,(0,154*i))
o.save(sys.argv[1])
