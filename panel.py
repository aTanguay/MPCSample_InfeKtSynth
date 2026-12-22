# SPDX-License-Identifier: AGPL-3.0-only
import json,math,shutil
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
from math import sin,cos,pi
root=Path('build/CartRack - VST - InfeKt')
root.mkdir(parents=True,exist_ok=True)
shutil.copy('build/infekt.so',root)
def write(name,d):(root/name).write_text(json.dumps(d,indent=2))
write('plugin.json',dict(name='InfeKt',manufacturer='CartRack',version='0.2.1',format='vst2',kind='instrument',uid='IkS1',numInputs=0,numOutputs=2,category='Synth',file64='infekt.so',license='AGPL-3.0-only',description='Three oscillator InfeKt voice'))
font='fonts/InterTight[wght].ttf'
def face(size):
 f=ImageFont.truetype(font,size);f.set_variation_by_axes([680]);return f
cream='#f5e8cc'
strip=Image.new('RGBA',(64,64*48))
for frame in range(48):
 im=Image.new('RGBA',(256,256));d=ImageDraw.Draw(im)
 a=(frame/47-.5)*5*pi/3
 def point(t,r):return (128+r*sin(t),128-r*cos(t))
 d.ellipse((3,3,253,253),fill='#080809')
 for i in range(48):
  t=i*pi/24+a
  d.line([point(t,95),point(t,120)],fill='#373637',width=6)
 d.ellipse((33,33,223,223),fill='#161617')
 for y in range(46,211):
  w=math.sqrt(82**2-(128-y)**2)
  b=int(45+14*cos(y/31)+3*sin(y*2))
  d.line((128-w,y,128+w,y),fill=(b+4,b+2,b-5))
 d.line([point(a,82),point(a,124)],fill="#FF6640",width=16)
 strip.paste(im.resize((64,64),Image.Resampling.LANCZOS),(0,frame*64))
strip.save(root/'dial.png')
keys=[p['name'] for p in json.load(open('params.json'))['params']]
labels=[k.upper() for k in keys]
pages=[];skins={}
for i,(title,_,_) in enumerate(json.load(open('build/info.json'))['pages']):
 params=keys[i*3:i*3+3]
 pages.append(dict(name=title,params=params,picture=dict(kind='value',params=params)))
 im=Image.new('RGB',(320,218),'#222121');d=ImageDraw.Draw(im)
 for x in range(320):
  c=(104+x%4,25,37+int(6*sin(x/33)))
  d.line((x,0,x,217),fill=c)
 d.rounded_rectangle((7,49,312,194),radius=5,fill="#242127")
 d.text((20,19),'InfeKt',font=face(21),fill='#fff0d5')
 if i==16:d.text((20,5),'0.2',font=face(11),fill=cream)
 d.text((93,23),title,font=face(16),fill=cream)
 d.line((19,49,300,49),fill='#e16a52')
 controls=[]
 for j,key in enumerate(params):
  x=60+j*100
  d.text((x,57),labels[3*i+j],font=face(15),fill=cream,anchor='mt')
  for k in range(11):
   a=(k-5)*pi/6
   d.line([(x+r*sin(a),120-r*cos(a)) for r in (35,40)],fill=cream,width=2)
  controls.extend([dict(param=key,kind='knob',strip='dial.png',frames=48,x=x-32,y=88),dict(param=key,kind='value',x=x-48,y=160,w=96,h=28,size=20,align='center',colour='FFCA85')])
 im.save(root/(str(i)+'.png'))
 skins[title]=dict(background=str(i)+'.png',controls=controls)
write('sample-pages.json',{'sample-pages':1,'plugin':{'vst2':'IkS1'},'pages':pages,'skin':{'pages':skins}})
