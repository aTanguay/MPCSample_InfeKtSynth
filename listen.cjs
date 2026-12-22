// SPDX-License-Identifier: AGPL-3.0-only
// Original four-chord listening test. Four stereo excerpts, each with a tail.
const fs=require('fs'),mod=new WebAssembly.Module(fs.readFileSync('build/infekt.wasm'))
const frames=44100*7,ids=[0,27,194,202],wav=Buffer.alloc(44+frames*4*ids.length)
wav.write('RIFF');wav.writeUInt32LE(wav.length-8,4);wav.write('WAVEfmt ',8)
for(const [i,n] of [[16,16],[24,44100],[28,176400],[40,wav.length-44]])wav.writeUInt32LE(n,i)
for(const [i,n] of [[20,1],[22,2],[32,4],[34,16]])wav.writeUInt16LE(n,i)
wav.write('data',36)
for(const [section,id] of ids.entries()){
 const e=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:{random_get:()=>1}}).exports
 e._initialize();e.init();e.param(48,id)
 const notes=[[48,55,62,64],[45,52,59,60],[41,48,55,57],[43,50,57,59]][section]
 const pcm=new Float32Array(frames*2)
 let peak=0
 for(let b=0;b*128<frames;b++){
  for(let k=0;k<4;k++){
   if(b===[0,93,192,290][k])e.note(144,notes[k],94-k*4)
   if(b===1280+12*k)e.note(128,notes[k],0)
  }
  const x=new Float32Array(e.memory.buffer,e.process(),256)
  for(let j=0;j<128&&b*128+j<frames;j++){
   let f=b*128+j
   for(let c=0;c<2;c++){
    const v=x[128*c+j]*Math.min(1,(frames-f)/30000,f/64)
    peak=Math.max(peak,Math.abs(v));pcm[2*f+c]=v
   }
  }
 }
 console.log(id,peak)
 for(let i=0;i<pcm.length;i++)wav.writeInt16LE(Math.round(pcm[i]*23000/peak),44+section*frames*4+i*2)
}
fs.writeFileSync('build/InfeKt-Listen.wav',wav)
