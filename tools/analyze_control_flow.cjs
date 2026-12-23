#!/usr/bin/env node
// Offline metadata and bounded RV32IMC control-flow analysis. No vendor code or images bundled.
// Usage: node tools/analyze_control_flow.cjs /path/to/pinned/Panda_Breath
const fs = require("node:fs");
const path = require("node:path");
const crypto = require("node:crypto");
const jobs = [
  [
    "1.0.1",
    "Firmware/1.0.1/panda_breath_v1.0.1.bin",
    "1aa0d3695f1dad183c419ae0d4caf741839779de",
    1007576432,
    116,
    1107344016,
    1107345232,
    1077445572
  ],
  [
    "1.0.2",
    "Firmware/1.0.2/panda_breath_v1.0.2.bin",
    "fec40a7036563b4271f36333750a12d5d87a779e",
    1007576432,
    116,
    1107344076,
    1107345046,
    1077445572
  ],
  [
    "1.0.3",
    "Firmware/1.0.3/panda_breath_v1.0.3.bin",
    "7ecca878477126bdd4df0bdb240928211c3ef189",
    1007576552,
    116,
    1107347650,
    1107348620,
    1077445642
  ],
  [
    "1.0.4",
    "Firmware/1.0.4/panda_breath_v1.0.4.bin",
    "1e4afa90264f64227feebbdbf78a55e99cbde610",
    1007576632,
    116,
    1107349444,
    1107350414,
    1077445642
  ],
  [
    "1.0.5",
    "Firmware/1.0.5/panda_breath_v1.0.5.bin",
    "80483ad1f35841b8c7c95ceea85f2ceb532d6612",
    1007576656,
    116,
    1107349458,
    1107350428,
    1077445642
  ],
  [
    "04.00.00.02",
    "Firmware/04.00.00.02/panda_breath_04.00.00.02.bin",
    "5ec0b14457892932d9faf7d2a1d7c184c2e8513e",
    1007683460,
    100,
    1107330472,
    1107332974,
    1108243814
  ]
];
function parseImage(b){const d=new DataView(b.buffer,b.byteOffset,b.byteLength);if(b.length<24||b[0]!==0xe9||d.getUint16(12,true)!==5)throw Error("not ESP32-C3 image");let o=24,cs=0xef,segments=[];for(let i=0;i<b[1];i++){if(o+8>b.length)throw Error("truncated header");let addr=d.getUint32(o,true),len=d.getUint32(o+4,true);o+=8;if(o+len>b.length)throw Error("truncated segment");segments.push({addr,len,off:o});for(let j=o;j<o+len;j++)cs^=b[j];o+=len;}if(b[o|15]!==cs)throw Error("checksum");return {b,d,segments};}

function sliceAt(img,a,n){let s=img.segments.find(s=>a>=s.addr&&a+n<=s.addr+s.len);if(!s)throw Error("unmapped address");return img.b.subarray(s.off+a-s.addr,s.off+a-s.addr+n);}

function signed(x,n){return (x<<(32-n))>>(32-n);}

function decode(h,w,pc){
 if((h&3)!==3){
  const q=h&3,f=h>>>13,rd=(h>>>7)&31,rs=(h>>>2)&31;
  if(h===0||h===0x9002)return {n:2,k:"stop"};
  if(q===1&&(f===1||f===5)){let v=((h>>>12&1)<<11)|((h>>>11&1)<<4)|((h>>>9&3)<<8)|((h>>>8&1)<<10)|((h>>>7&1)<<6)|((h>>>6&1)<<7)|((h>>>3&7)<<1)|((h>>>2&1)<<5);return {n:2,k:f===1?"call":"jump",target:pc+signed(v,12)}}
  if(q===1&&(f===6||f===7)){let v=((h>>>12&1)<<8)|((h>>>10&3)<<3)|((h>>>5&3)<<6)|((h>>>3&3)<<1)|((h>>>2&1)<<5);return {n:2,k:"branch",target:pc+signed(v,9)}}
  if(q===2&&f===4&&rs===0){if(!(h&4096))return {n:2,k:rd===1?"return":"indirect_jump"};return {n:2,k:rd?"indirect_call":"stop"};}
  return {n:2,k:"linear"};
 }
 if(w===null||(h&31)===31)return {n:2,k:"stop"};
 const op=w&127,rd=(w>>>7)&31,rs1=(w>>>15)&31;
 if(op===0x6f){let v=((w>>>31)<<20)|((w>>>21&1023)<<1)|((w>>>20&1)<<11)|((w>>>12&255)<<12);return {n:4,k:rd===0?"jump":rd===1||rd===5?"call":"unknown_jump",target:pc+signed(v,21)}}
 if(op===0x63){let v=((w>>>31)<<12)|((w>>>25&63)<<5)|((w>>>8&15)<<1)|((w>>>7&1)<<11);return {n:4,k:"branch",target:pc+signed(v,13)}}
 if(op===0x67){return {n:4,k:rd===0&&rs1===1&&(w>>>20)===0?"return":rd===1||rd===5?"indirect_call":"indirect_jump"}}
 if(op===0x73&&((w>>>12)&7)===0)return {n:4,k:"stop"};
 return {n:4,k:"linear"};
}

function walk(img,start,limit,delay){
 const seen=new Map,queue=[start],external=new Set,overlap=new Set,occupied=new Map,edges=new Set,calls=[],delays=[];let backward=0;
 while(queue.length){const pc=queue.pop();if(seen.has(pc))continue;if(pc<start||pc>=start+limit||(pc&1)){external.add(pc);continue;}
  let bytes;try{bytes=sliceAt(img,pc,2)}catch{external.add(pc);continue;}let h=bytes[0]|bytes[1]<<8,w=null;if((h&3)===3){try{let v=sliceAt(img,pc,4);w=(v[0]|v[1]<<8|v[2]<<16|v[3]<<24)>>>0}catch{}}
  const x=decode(h,w,pc);seen.set(pc,x);for(let i=0;i<x.n;i+=2){let a=pc+i;if(occupied.has(a)&&occupied.get(a)!==pc)overlap.add(a);occupied.set(a,pc);}
  const add=t=>{edges.add(pc+":"+t);if(t<pc)backward++;queue.push(t)};
  if(x.k==="call"){calls.push({pc,target:x.target});if(x.target===delay)delays.push(pc);add(pc+x.n)}
  else if(x.k==="branch"){add(x.target);add(pc+x.n)}
  else if(x.k==="jump"){add(x.target)}
  else if(x.k==="linear"||x.k==="indirect_call"){add(pc+x.n)}
 }
 const hist={};for(let x of seen.values())hist[x.k]=(hist[x.k]??0)+1;
 const h=x=>"0x"+x.toString(16);
 return {entry:h(start),window_bytes:limit,instruction_starts:seen.size,decoded_bytes:occupied.size*2,edge_candidates:edges.size,backward_edges:backward,kinds:hist,outside_window_successors:[...external].sort((a,b)=>a-b).map(h),overlapping_halfwords:overlap.size,direct_call_sites:calls.sort((a,b)=>a.pc-b.pc).map(c=>({pc:h(c.pc),target:h(c.target)})),distinct_direct_targets:new Set(calls.map(c=>c.target)).size,known_delay_calls:delays.sort((a,b)=>a-b).map(h),complete_function_claim:false};
}

function compare(a,b){let same=0,n=Math.min(a.length,b.length);for(let i=0;i<n;i++)if(a[i]===b[i])same++;return {bytes_compared:n,identical_bytes:same,equal:same===n&&a.length===b.length};}

function codeWindow(img,a,n){return sliceAt(img,a,n);}

function analyze(items){let out=items.map(({j,img})=>{let [version,path,blob,lut,count,temp,control,delay]=j;let bytes=sliceAt(img,lut,count*4),dv=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength),vals=Array.from({length:count},(_,i)=>dv.getFloat32(i*4,true));return {version,path,git_blob:blob,table:{address:"0x"+lut.toString(16),entries:count,finite:vals.every(Number.isFinite),strictly_decreasing:vals.slice(1).every((v,i)=>v<vals[i]),strictly_increasing:vals.slice(1).every((v,i)=>v>vals[i])},temperature_task:walk(img,temp,512,delay),control_task_candidate:walk(img,control,4096,delay)};});
 let ref=items[0];for(let i=0;i<items.length;i++){let {j,img}=items[i];out[i].table.prefix_comparison_to_1_0_1=compare(sliceAt(ref.img,ref.j[3],Math.min(ref.j[4],j[4])*4),sliceAt(img,j[3],Math.min(ref.j[4],j[4])*4));}
 let a=items[3],b=items[4];return {schema:1,date:"2026-12-24",source_commit:"2b9596864c24d57048f6ae2f8554dceb617c3241",method:"Bounded RV32IMC direct CFG walk. Calls are not descended; direct/conditional branches are followed only inside windows; indirect jumps stop. Not complete function or safety reachability proof.",images:out,raw_window_comparison_1_0_4_to_1_0_5:{temperature_entry:[32,64,128].map(n=>compare(codeWindow(a.img,a.j[5],n),codeWindow(b.img,b.j[5],n))),control_entry:[64,128,256].map(n=>compare(codeWindow(a.img,a.j[6],n),codeWindow(b.img,b.j[6],n)))}};
}

function selfTest(){let pc=0x1000;let checks=[decode(0xa001,null,pc).k==="jump"&&decode(0xa001,null,pc).target===pc,decode(0x2001,null,pc).k==="call",decode(0x8082,null,pc).k==="return",decode(0xc001,null,pc).k==="branch",decode(0x00ef,0x008000ef,pc).target===pc+8,decode(0x0063,0x00000463,pc).target===pc+8,decode(0x8067,0x00008067,pc).k==="return"];if(checks.some(x=>!x))throw Error("decoder self-test failed");return checks.length;}
const tests = selfTest();
if (process.argv[2] === "--self-test") { console.log("PASS", tests); process.exit(0); }
if (!process.argv[2]) throw Error("provide official repository checkout");
const items = jobs.map(j => {
  const b=fs.readFileSync(path.join(process.argv[2],j[1]));
  const got=crypto.createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex");
  if(got!==j[2]) throw Error("unexpected Git blob: "+j[1]);
  return {j,img:parseImage(b)};
});
const result=analyze(items); result.decoder_selftest_cases=tests;
console.log(JSON.stringify(result,null,2));
