"""Verify the PNG alpha, range banner, R1 guide color and optional restored pixels."""
import csv, sys, hashlib
from pathlib import Path
from PIL import Image
import numpy as np
root=Path(__file__).parent
run=sys.argv[1]
with (root/('png-'+run+'.csv')).open('w',newline='') as out:
    w=csv.writer(out)
    w.writerow(['target','width','height','alpha_min','alpha_max','bannerPixels','markerPixels','differentPixelsVsTicks','sha256'])
    for name in ['main','entire']:
        file=root/('range30-'+run+'-'+name+'.png')
        a=np.asarray(Image.open(file).convert('RGBA'))
        ref=np.asarray(Image.open(root/('range30-ticks-'+name+'.png')).convert('RGBA'))
        counts=[int(np.sum(np.all(a[:,:,:3]==color,axis=2))) for color in [[81,64,96],[153,102,218]]]
        delta=int(np.sum(np.any(a!=ref,axis=2)))
        r=[name,a.shape[1],a.shape[0],a[:,:,3].min(),a[:,:,3].max(),*counts,delta,hashlib.sha256(file.read_bytes()).hexdigest()]
        print(r)
        w.writerow(r)
        assert r[3]==255 and counts[0]>100 and counts[1]>20
