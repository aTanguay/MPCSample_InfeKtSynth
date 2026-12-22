// SPDX-License-Identifier: AGPL-3.0-only
const fs=require('fs'),assert=require('node:assert/strict')
const mod=new WebAssembly.Module(fs.readFileSync('build/infekt.wasm'))
const e=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:{random_get:()=>1}}).exports
const info=require('./build/info.json')
const ref=fs.readFileSync('build/reference.raw')
let err=0
e._initialize();e.init()
for(let id=0;id<256;id++){
 e.param(48,id)
 e.note(144,60,100)
 let peak=0
 for(let b=0;b<560;b++){
  if(b===480)e.note(128,60,0)
  const a=new Float32Array(e.memory.buffer,e.process(),256)
  for(let j=0;j<256;j++){
   peak=Math.max(peak,Math.abs(a[j]))
   if(id===0&&b<192)err=Math.max(err,Math.abs(a[j]-ref.readFloatLE((b*256+j)*4)))
  }
 }
 assert(peak>.00001&&peak<=1,info.titles[id])
}
console.log('256 browser programs, A001 maximum difference',err)
assert(err<.00001)
