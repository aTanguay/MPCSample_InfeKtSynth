# SPDX-License-Identifier: AGPL-3.0-only
from pathlib import Path
import json,base64,re
s=Path('template.html').read_text()
ps=json.load(open('params.json'))['params']
info=json.load(open('build/info.json'))
def replace(start,end,body):
 global s
 a=s.index(start);b=s.index(end,a)
 s=s[:a]+body+'\n'+s[b:]
replace('const pages=', '// UI',"""
const pages="""+json.dumps([x[0] for x in info['pages']])+"""
const spec="""+json.dumps(ps)+"""
const opts="""+json.dumps(info['labels'])+"""
const keys=spec.map(p=>p.key)
const patches="""+json.dumps(dict(zip(info['titles'],info['bank']))).replace('<',r'\u003c')+"""
const titles=Object.keys(patches)
function decode(p){
 if(p.version!==1||p.engine!=='infekt'||!p.values)throw Error('Expected InfeKt JSON')
 return spec.map(({key,min,max})=>{const v=p.values[key];if(!Number.isInteger(v)||v<min||v>max)throw Error('Invalid '+key);return v})
}
function encode(a){return {version:1,engine:'infekt',values:Object.fromEntries(keys.map((k,i)=>[k,a[i]]))}}
""")
replace('function stop()', 'let timer', """
const wasm='"""+base64.b64encode(Path('build/infekt.wasm').read_bytes()).decode()+"""'
let dsp,node
function update(){if(dsp){dsp.param(48,a[48]);a.forEach((v,i)=>{if(i!==48)dsp.param(i,v)})}}
const notes=new Set()
function stop(){if(dsp){dsp.note(176,64,0);dsp.note(176,1,0);dsp.note(224,0,64);dsp.note(176,120,0)}for(let n of notes)dsp.note(128,n,0);notes.clear()}
function play(n,velocity=105){
 if(!ctx){
 const mod=new WebAssembly.Module(Uint8Array.from(atob(wasm),c=>c.charCodeAt(0)))
 dsp=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:{random_get:()=>1}}).exports
 dsp._initialize();dsp.init();update()
 ctx=new AudioContext({sampleRate:44100})
 node=ctx.createScriptProcessor(1024,0,2)
 node.onaudioprocess=ev=>{
 const l=ev.outputBuffer.getChannelData(0),r=ev.outputBuffer.getChannelData(1)
 for(let i=0;i<l.length;i+=128){
 const samples=new Float32Array(dsp.memory.buffer,dsp.process(),256)
 l.set(samples.subarray(0,128),i);r.set(samples.subarray(128),i)
 }}
 node.connect(ctx.destination)
 }
 ctx.resume()
 if(!notes.has(n)){dsp.note(144,n,velocity);notes.add(n)}
}
function change(){stop();draw();update();if(held)play(48)}
function norm(j){return (a[j]-spec[j].min)/(spec[j].max-spec[j].min)}
""")
replace('function display(j)', 'function draw()', """
function display(j){
 const v=a[j]
 if(j===48)return titles[v].slice(0,4)
 if(opts[j][v])return opts[j][v]
 return String(v)
}
""")
s=s.replace('a[j]/100','norm(j)').replace('a[j]*3-150','norm(j)*300-150').replace('Math.max(0,Math.min(100,','Math.max(spec[j].min,Math.min(spec[j].max,').replace('*.65,true','*(spec[j].max-spec[j].min)/155,true').replace('patches.Init[j]','spec[j].default').replace('(page+3)%4','(page+16)%17').replace('(page+1)%4','(page+1)%17').replace('draw();if(held)play(0)','change()').replace('held?play(0):stop()','held?play(48):stop()')
s=s.replace("d.setAttribute('aria-label',keys[j])","d.setAttribute('aria-label',keys[j]);d.setAttribute('aria-valuemin',spec[j].min);d.setAttribute('aria-valuemax',spec[j].max)")
replace("window.onblur=", "$('#save').onclick", """
const keyboard='asdfghjk',scale=[48,50,51,53,55,56,58,60]
function performanceKey(e,down){
 if(!dsp)return false
 const k=e.key.toLowerCase()
 if(k==='m'||k==='p')dsp.note(176,k==='m'?1:64,down?127:0)
 else if(k==='z'||k==='x')dsp.note(224,down&&k==='x'?127:0,down?(k==='x'?127:0):64)
 else return false
 return true
}
window.onblur=()=>{dismiss();stop();held=false;$('#hold').classList.remove('on')}
window.onkeydown=e=>{
 if(!e.ctrlKey&&!e.metaKey&&performanceKey(e,true))return
 if(e.key==='Escape'){dismiss();stop();held=false;$('#hold').classList.remove('on');return}
 if(e.key==='['||e.key===']'){ $(e.key==='['?'#prev':'#next').click();return }
 let i=keyboard.indexOf(e.key.toLowerCase());if(i<0||e.repeat||e.metaKey||e.ctrlKey)return
 e.preventDefault();play(scale[i],e.shiftKey?40:105)
}
window.onkeyup=e=>{if(performanceKey(e,false))return;const n=scale[keyboard.indexOf(e.key.toLowerCase())];if(notes.has(n)&&!(held&&n===48)){dsp.note(128,n,0);notes.delete(n)}}
""")
s=s.replace("keys[j]", "spec[j].name")
s=s.replace("paint();update();show(j,dragging)", """if(j===48){const id=a[48];bank.value=titles[id];const last=a.slice(-2);a=patches[bank.value].slice();a.splice(49,2,...last);stop();update();if(held)play(48)}
 else if(dsp)dsp.param(j,a[j])
 paint();show(j,dragging)""")
s=s.replace("a=patches[bank.value].slice();change()", "a=patches[bank.value].slice(0,49).concat(a.slice(49));change()").replace('bank.selectedIndex=-1','bank.value=titles[a[48]]').replace("'0'+(page+1)","String(page+1).padStart(2,'0')")
s=s.replace('0.0.2','0.1.0').replace('Web Audio sketch · Original FMini DSP pending','Shift plays softly · M wheel · P sustain · Z / X bend · Esc panic').replace('FMini','InfeKt').replace('17cqw','11cqw').replace('5cqw,24px','4cqw,22px')
s=s.replace('</footer>','<br><small>InfeKt-FM1 · J0KERPACK / efthymik · CartRack port<br>Factory sounds by Manuel Schleis, Alan Marcero and Sete</small></footer>')
s=s.replace('</style>',"""main{background:#41131d;padding:0 1.5%}article{background:linear-gradient(140deg,#a13240,#5c1528 60%,#400f1e)}fieldset{background:#232128;border-color:#d5938c}h1{font-family:Helvetica;font-weight:900}legend{background:#271f24;padding:5px 12px}i{background:radial-gradient(circle,#47454a 0%,#222126 50%,#121114 51% 61%,transparent 62%),repeating-conic-gradient(#070707 0 4deg,#353337 4deg 8deg)}i:before{background:#ff713f}#load{background:#ccc6bf}#bank{max-width:63%}#hold{background:#ff7450}#hold.on{background:#ffbb75}footer small{letter-spacing:1px}output{font-size:clamp(11px,3.3cqw,18px)}.browse{display:flex;gap:6px;justify-content:center;margin:14px 0 0}.browse button{padding:7px 12px;background:#2b1b23;color:#ffd9ac}#big{font-size:10cqw}</style>""")
s=s.replace('</header>',"""</header><div class="browse"><button id="back">− Patch</button><button id="flip">A / B</button><button id="forward">+ Patch</button></div>""")
s=s.replace('draw()\n</script>',"""for(const [id,step] of [['back',-1],['flip',128],['forward',1]])$('#'+id).onclick=()=>{bank.selectedIndex=(bank.selectedIndex+step+256)%256;bank.onchange()}
draw()
</script>""")
Path('build/InfeKt-0.1.0.html').write_text(s)
