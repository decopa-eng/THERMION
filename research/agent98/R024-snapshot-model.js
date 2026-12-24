"use strict";
// Original abstract sequential-interleaving model. No actual device or shared-memory operations.
function runModel(){
 const results=[];
 function enumerate(w,r,visit){
  const trace=[];
  function go(i,j){if(i===w&&j===r){visit(trace);return}
   if(i<w){trace.push("W");go(i+1,j);trace.pop()}
   if(j<r){trace.push("R");go(i,j+1);trace.pop()}
  }go(0,0)
 }
 function sequence(n,mod,policy){
  let total=0,accepted=0,mixed=0,coherent=0,rejected=0,witness=null;
  enumerate(4*n,4,t=>{
   let s=0,a=0,b=0,wi=0,ri=0,lo,hi,x,y;
   for(const step of t){
    if(step==="W"){const g=1+Math.floor(wi/4);switch(wi++%4){case 0:s++;break;case 1:a=g;break;case 2:b=g;break;case 3:s++;break}if(mod)s%=mod}
    else switch(ri++){case 0:lo=s;break;case 1:x=a;break;case 2:y=b;break;case 3:hi=s;break}
   }
   const ok=policy==="no_validation"||lo===hi&&(policy==="equal_only"||lo%2===0);
   total++;if(ok){accepted++;if(x===y)coherent++;else{mixed++;witness??={trace:t.join(""),lo,hi,x,y}}}else rejected++;
  });
  return {family:"sequence",writes:n,modulus:mod,policy,total,accepted,mixed,coherent,rejected,witness}
 }
 function slots(n,policy){
  let total=0,accepted=0,mixed=0,coherent=0,rejected=0,witness=null;
  enumerate(3*n,4,t=>{
   const slot=[[0,0],[-1,-1]];let active=0,wi=0,ri=0,start,end,x,y;
   for(const step of t){
    if(step==="W"){const g=1+Math.floor(wi/3),dest=g%2;switch(wi++%3){case 0:slot[dest][0]=g;break;case 1:slot[dest][1]=g;break;case 2:active=dest;break}}
    else switch(ri++){case 0:start=active;break;case 1:x=slot[start][0];break;case 2:y=slot[start][1];break;case 3:end=active;break}
   }
   const ok=policy==="index_once"||start===end;
   total++;if(ok){accepted++;if(x===y)coherent++;else{mixed++;witness??={trace:t.join(""),start,end,x,y}}}else rejected++;
  });return {family:"two_slots",writes:n,policy,total,accepted,mixed,coherent,rejected,witness}
 }
 for(let n=1;n<=4;n++){for(const mod of [0,2,4,8,16])results.push(sequence(n,mod,"even_equal"));for(const p of ["equal_only","no_validation"])results.push(sequence(n,0,p));for(const p of ["index_once","index_recheck"])results.push(slots(n,p))}
 for(const r of results){if(r.total!==r.accepted+r.rejected||r.accepted!==r.mixed+r.coherent||Boolean(r.mixed)!==Boolean(r.witness))throw Error("partition");if(r.family==="sequence"&&r.policy==="even_equal"&&(r.modulus===0||2*r.writes<r.modulus)&&r.mixed!==0)throw Error("no-wrap invariant")}
 const sum=results.reduce((a,r)=>{for(const k of ["total","accepted","mixed","coherent","rejected"])a[k]+=r[k];return a},{total:0,accepted:0,mixed:0,coherent:0,rejected:0});
 return {results,sum}
}
function multiWriter(){
 const trace=[],count={total:0,accepted:0,mixed:0,coherent:0,rejected:0,acceptedWhileWriterActive:0,witness:null};
 function visit(){
  let s=0,a=0,b=0,lo,hi,x,y,activeAtStart,activeAtEnd;const pos={A:0,B:0,R:0};let active=0;
  for(const step of trace){
   if(step==="R"){switch(pos.R++){case 0:lo=s;activeAtStart=active;break;case 1:x=a;break;case 2:y=b;break;case 3:hi=s;activeAtEnd=active;break}}
   else {const gen=step==="A"?1:2;switch(pos[step]++){case 0:s++;active++;break;case 1:a=gen;break;case 2:b=gen;break;case 3:s++;active--;break}}
  }
  count.total++;if(lo===hi&&lo%2===0){count.accepted++;if(activeAtStart||activeAtEnd)count.acceptedWhileWriterActive++;if(x!==y){count.mixed++;count.witness??={trace:trace.join(""),lo,hi,x,y,activeAtStart,activeAtEnd}}else count.coherent++}else count.rejected++;
 }
 function go(a,b,r){if(a===4&&b===4&&r===4){visit();return}if(a<4){trace.push("A");go(a+1,b,r);trace.pop()}if(b<4){trace.push("B");go(a,b+1,r);trace.pop()}if(r<4){trace.push("R");go(a,b,r+1);trace.pop()}}
 go(0,0,0);if(count.total!==34650||!count.mixed||count.total!==count.accepted+count.rejected||count.accepted!==count.mixed+count.coherent)throw Error("multiwriter invariant");return count
}
console.log(JSON.stringify({singleWriter:runModel(),multipleWriters:multiWriter()},null,2));
