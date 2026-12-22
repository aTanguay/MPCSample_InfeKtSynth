# SPDX-License-Identifier: AGPL-3.0-only
import json
from pathlib import Path
raw=Path('build/raw').read_text().splitlines()
bank=[list(map(int,row.split())) for row in raw[:256]]
assert len(raw)==512 and all(len(b)==277 for b in bank)
meta=[l.split('|') for l in raw[256:]]
titles=[f"{'AB'[i//128]}{1+i%128:03} "+''.join(chr(x) if 32<=x<=126 else ' ' for x in p[240:250]).strip() for i,p in enumerate(bank)]
pages=[
 ('FILTER 1','Cutoff Reso EnvAmt',[40,42,44]),
 ('FILTER 2','Cut2 Reso2 Env2',[41,43,45]),
 ('COLOR','Drive Chorus Phaser',[229,105,213]),
 ('SPACE','FXMode Send Fdbk',[112,113,115]),
 ('TIME','Time Decay Room',[114,116,117]),
 ('SHIMMER','Shine ShMod Tone',[256,260,259]),
 ('AMP ENV','Attack Sustain Release',[59,61,63]),
 ('CONTOUR','AmpDec FAtk FDecay',[60,54,55]),
 ('FILTERS','Type1 Type2 Route',[51,52,53]),
 ('OSC MIX','Shape1 Shape2 Balance',[17,22,33]),
 ('TUNING','Semi1 Semi2 Detune',[20,25,26]),
 ('TEXTURE','Sub FM Noise',[34,27,37]),
 ('MOTION','LFO1 LFO2 LFO3',[67,79,135]),
 ('UNISON','Unison Width Spread',[97,98,99]),
 ('FX TYPES','Dist Sat Color',[228,49,119]),
 ('VOICE','Keys Glide Arp',[94,5,129]),
 ('PATCH','Program Voices Output',[277,278,279])]
params=[];ids=[];labels=[]
for title,names,indices in pages:
 for k,j in zip(names.split(),indices):
  ids.append(j)
  top=int(meta[j][0]) if j<256 else {277:255,278:16,279:127}.get(j,127)
  if j==117:top=127
  if j<277 and max(p[j] for p in bank)>top: print('raw range',k,top,max(p[j] for p in bank))
  opts=meta[j][1:] if j<256 else []
  labels.append(opts)
  params.append(dict(key=k,name=k,min=int(j==278),max=top,default=(bank[0]+[0,8,100])[j],display='int' if top<64 or j==277 else 'float',dynamic_display=True,automatable=j!=277))
def save(name,obj):Path(name+'.json').write_text(json.dumps(obj,indent=2))
save('params',dict(name='InfeKt',params=params))
save('vst',dict(name='InfeKt',vendor='CartRack',uid='IkS1',version=21,so='infekt.so',params='params.json',programs={'param':'Program'},nrpn=False,defines={'NO_ENGINE_CHANGED':1,'HAS_SONG_POS':1},build=dict(root='.',sources=['port.c'])))
save('build/info',dict(pages=pages,titles=titles,labels=labels,ids=ids,bank=[[ (p+[i,8,100])[j] for j in ids] for i,p in enumerate(bank)]))
def arr(x):return json.dumps(x).replace('[','{').replace(']','}')
with open('build/bank.h','w') as f:
 print('#define N',len(ids),file=f)
 print('static const unsigned char factory[256][277]={'+','.join('{'+','.join(map(str,p))+'}' for p in bank)+'};',file=f)
 print('static const char *const titles[256]={'+','.join(map(json.dumps,titles))+'};',file=f)
 print('static const int indices[N]='+arr(ids)+';',file=f)
 print('static const char *const keys[N]='+arr([p['key'] for p in params])+';',file=f)
 for k in ['min','max']:print('static const int '+k+'s[N]='+arr([p[k] for p in params])+';',file=f)
 print('static const char *const options[N][128]={'+','.join('{'+','.join(map(json.dumps,t))+'}' if t else '{0}' for t in labels)+'};',file=f)
