#!/usr/bin/env node
// Independent synthetic research only.
function runTests(){
 const cases=[];const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
 // Synthetic byte records; not Klipper protocol implementation or hardware limits.
 function decode(bytes,next,interval,maxRecords=8){if(!Array.isArray(bytes)||!bytes.length||bytes.length%2||bytes.length/2>maxRecords||bytes.some(b=>!Number.isInteger(b)||b<0||b>255)||!Number.isSafeInteger(next)||!Number.isSafeInteger(interval)||interval<=0)return null;let n=bytes.length/2,start=next-n*interval;if(!Number.isSafeInteger(start)||start<0)return null;return Array.from({length:n},(_,i)=>({t:start+i*interval,value:bytes[2*i]+256*bytes[2*i+1]}));}
 for(let n=1;n<=8;n++){let raw=Array.from({length:2*n},(_,i)=>i%2?0:i/2);let samples=decode(raw,100,3);check("batch_"+n,samples.length===n&&samples.every((x,i)=>x.t===100-(n-i)*3&&x.value===i));}
 check("word_order",eq(decode([0x34,0x12,0xff,0xff],10,1),[{t:8,value:4660},{t:9,value:65535}]));
 for(const [i,v] of [[],[1],[1,2,3],Array(18).fill(0),[256,0],[-1,0],[0,1.5],[0,NaN],null].entries())check("invalid_record_"+i,decode(v,100,1)===null);
 for(const [i,[t,d]] of [[1,2],[0,0],[1,-1],[1,0.5],[NaN,1],[1,Infinity]].entries())check("invalid_clock_"+i,decode([0,0],t,d)===null);
 // Explicit local observation sequence, not transport's ACK sequence.
 function session(){let epoch=0,last=null,loss=false;return{reset(){epoch++;last=null;loss=false;return epoch;},accept(e,seq){if(e!==epoch)return "foreign";if(!Number.isInteger(seq)||seq<0||seq>=65536)return "invalid";if(last===null){last=seq;return "baseline";}let delta=(seq-last+65536)%65536;if(delta===0)return "duplicate";if(delta>=32768)return "ambiguous_or_old";last=seq;if(delta>1){loss=true;return "gap";}return "next";},loss(){return loss;}}}
 let s=session(),e=s.reset();check("first",s.accept(e,65534)==="baseline");check("next",s.accept(e,65535)==="next");check("rollover",s.accept(e,0)==="next");check("duplicate",s.accept(e,0)==="duplicate");check("gap",s.accept(e,2)==="gap"&&s.loss());check("old",s.accept(e,1)==="ambiguous_or_old");check("half_range",s.accept(e,32770)==="ambiguous_or_old");check("invalid_sequence",s.accept(e,65536)==="invalid");let old=e;e=s.reset();check("old_session",s.accept(old,3)==="foreign");check("new_session",s.accept(e,3)==="baseline"&&!s.loss());
 return {schema:1,scope:"Independent synthetic sample batch and observation sequence validation, not vendor packet format, parser conformance, real network, or physical measurement.",passed:cases.filter(x=>x.pass).length,total:cases.length,cases};
}
console.log(JSON.stringify(runTests(),null,2));
