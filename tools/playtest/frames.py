# frames.py VIDEO START SECONDS [EVERY N] ["(x0,y0,x1,y1)"]: up to 24 frames of a film on one sheet, /tmp/s.png
import subprocess,glob,sys,numpy as np
from PIL import Image,ImageDraw
v,ss,t=sys.argv[1:4]; step=int(sys.argv[4]) if len(sys.argv)>4 else 1; b=eval(sys.argv[5]) if len(sys.argv)>5 else (130,90,670,430)
subprocess.run('rm -rf /tmp/gl/f; mkdir /tmp/gl/f; ffmpeg -loglevel error -ss %s -i %s -t %s -vf fps=25 -compression_level 1 /tmp/gl/f/%%03d.png'%(ss,v,t),shell=True)
A=sorted(glob.glob('/tmp/gl/f/*.png'))[::step][:24]; g=[min(255,int(255*(i/255)**.65)) for i in range(256)]*3
w,h=400,int(400*(b[3]-b[1])/(b[2]-b[0])); o=Image.new('RGB',(1600,h*((len(A)+3)//4)))
for i,f in enumerate(A):
    im=Image.open(f).convert('RGB').point(g).crop(b).resize((w,h)); ImageDraw.Draw(im).text((4,4),str(i*step),fill='white'); o.paste(im,(i%4*w,i//4*h))
o.save('/tmp/s.png')
