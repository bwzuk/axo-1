// the writer as the main loop runs it: how good, how varied, how many tries
import { readFileSync } from "node:fs";
const w=+process.argv[2],N=["dub","techno","psy","d&b","electro","drift"][w],by=readFileSync("build/host/engine.wasm");
const H=readFileSync("firmware/src/dsp/best.h","utf8");
const mk=async(d)=>{const x=(await WebAssembly.instantiate(by)).instance.exports;x.h_init();x.h_dice(d);x.h_mode(0);return x};
const q=(a,p)=>{a=[...a].sort((x,y)=>x-y);return a[Math.min(a.length-1,Math.floor(a.length*p))]};
const kind=(u)=>w===3?"sung":u[317]?"stabs":u[322]?"sung":"riff";
const look=(x,p)=>{const u=new Uint8Array(x.memory.buffer,p,392).slice(),v=new DataView(u.buffer);const sung=u[322]||w===3;return{k:kind(u),r:u[317]?"c"+v.getUint32(176,true):v.getUint32(124,true)+"/"+u[172],n:sung?u.slice(328,352).join():u.slice(140,172).join(),b:v.getUint32(72,true)+"/"+u.slice(88,120).join(),p:u.slice(180,184).join(),ls:u[191],bs:u[189],cs:u[190]}};
const pk={},nw={},x0=await mk(1);for(let i=0;i<200;i++){const p=x0.h_tune(w,i);if(w===3)continue;(pk[look(x0,p).k]??=[]).push(x0.h_mark())}
let tries=[],near=0,pairs=0,all=[],lookP=[],nearP=0;
for(let i=0;i<200;i++){const p=x0.h_tune(w,i);lookP.push(look(x0,p))}
const J=(a,b)=>(a.r===b.r)+(a.n===b.n)+(a.b===b.b);
for(let i=1;i<200;i++){nearP+=J(lookP[i],lookP[i-1])}
for(let d=0;d<6;d++){const x=await mk(1000+d*77);x.h_world(w,0);x.h_play(1);x.h_render();let got=[],calls=0,last=0;
 while(got.length<50){x.h_write();calls++;const n=x.h_ready(w,0);if(n){const p=x.h_tune(w,n),m=x.h_mark(),l=look(x,p);(nw[l.k]??=[]).push(m);got.push(l);all.push(l);tries.push(calls);calls=0;x.h_world(w,n);for(let i=0;i<620;i++)x.h_render();}
  if(calls>4000)throw Error("stuck")}
 for(let i=1;i<got.length;i++){near+=J(got[i],got[i-1]);pairs++}}
const u=(k)=>new Set(all.map(a=>a[k])).size,uP=(k)=>new Set(lookP.map(a=>a[k])).size;
console.log(N.padEnd(8),Object.keys(nw).map(k=>`${k} ${(nw[k].length/3)|0}%: new low/mid ${q(nw[k],.1)}/${q(nw[k],.5)}${pk[k]?`, picked ${q(pk[k],.1)}/${q(pk[k],.5)}`:""}`).join(" | "),`| pictures a tune: middle ${q(tries,.5)}, most ${q(tries,1)} | same as the one before: new ${(near/pairs).toFixed(2)}, picked ${(nearP/199).toFixed(2)} | of 300 new: rhythms ${u("r")} tunes ${u("n")} bass ${u("b")} chords ${u("p")} (picked 200: ${uP("r")} ${uP("n")} ${uP("b")} ${uP("p")})`)
