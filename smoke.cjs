const {JSDOM}=require('jsdom'),fs=require('fs'),assert=require('assert')
let node
const dom=new JSDOM(fs.readFileSync('build/InfeKt-0.1.0.html','utf8'),{runScripts:'dangerously',beforeParse(w){
 w.AudioContext=class{resume(){}createScriptProcessor(){return node={connect(){}}}}
}})
const w=dom.window,d=w.document
assert.equal(d.querySelectorAll('option').length,256)
d.querySelector('#hold').click()
const buf=new Float32Array(1024)
for(let k=0;k<30;k++)node.onaudioprocess({outputBuffer:{getChannelData:()=>buf}})
assert(buf.some(x=>Math.abs(x)>.01))
for(let i=0;i<17;i++){
 const dial=d.querySelector('.dial')
 dial.onwheel({preventDefault(){},deltaY:-1})
 assert(d.querySelector('#focus.active'))
 assert(d.querySelector('#big').textContent.length)
 d.querySelector('#next').click()
 assert(!d.querySelector('#focus.active'))
}
w.eval("for(const v of Object.values(patches)){if(String(decode(encode(v)))!==String(v))throw Error('patch')}")
d.querySelector('#hold').click();assert.equal(d.querySelector('#bank').selectedIndex,1);d.querySelector('#flip').click();assert.equal(d.querySelector('#bank').selectedIndex,129)
d.querySelector('#back').click();assert.equal(d.querySelector('#bank').selectedIndex,128)
w.close();console.log('DOM, audio, dial, zoom, banking and patch checks passed')
