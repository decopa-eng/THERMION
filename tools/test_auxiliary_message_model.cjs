#!/usr/bin/env node
// Independent synthetic test model; not production code.
const fs=require("node:fs");
const path=require("node:path");
function runTests(f){
 const cap=4096;
 const canonical=JSON.stringify(f.canonical_response);
 function model(){
  let epoch=0,buf="",failed=false,active=false,commits=[];
  return {
   connect(){epoch++;buf="";failed=false;active=true;return epoch},
   disconnect(){active=false;buf="";failed=false},
   feed(e,chunk,last){
    if(!active||e!==epoch)return "stale";
    if(failed)return "rejected";
    if(chunk.length>cap-buf.length){buf="";failed=true;return "oversize";}
    buf+=chunk;
    if(!last)return "pending";
    try{const value=JSON.parse(buf);buf="";if(!value||value.jsonrpc!=="2.0"||value.id!==1||!value.result||typeof value.result!=="object"){failed=true;return "invalid";}commits.push(value);return "accepted";}catch{buf="";failed=true;return "invalid";}
   },
   commits(){return commits.slice()}
  };
 }
 const results=[];
 function check(name,ok,detail){results.push({name,pass:!!ok,detail});if(!ok)throw Error(name);}
 for(const c of f.cases){
  const n=c.bytes,s=c.payload;
  const patterns=[["whole",[s]],["halves",[s.slice(0,Math.floor(n/2)),s.slice(Math.floor(n/2))]],["127-char",s.match(/[\s\S]{1,127}/g)],["one-char",Array.from(s)]];
  for(const [pattern,parts] of patterns){
   let m=model(),e=m.connect(),status,early=false;
   for(let i=0;i<parts.length;i++){status=m.feed(e,parts[i],i===parts.length-1);if(i<parts.length-1&&m.commits().length)early=true;}
   const accept=n<=cap;check(`${n}/${pattern}`,!early&&(accept?status==="accepted"&&m.commits().length===1&&JSON.stringify(m.commits()[0])===canonical:m.commits().length===0&&(status==="oversize"||status==="rejected")),accept?"accepted only at completion":"rejected without publication");
  }
 }
 let m=model(),e=m.connect();check("partial-before-disconnect",m.feed(e,canonical.slice(0,10),false)==="pending"&&m.commits().length===0,"no partial publication");
 m.disconnect();check("after-disconnect",m.feed(e,canonical.slice(10),true)==="stale"&&m.commits().length===0,"disconnected epoch ignored");
 let e2=m.connect();check("late-prior-epoch",m.feed(e,canonical,true)==="stale"&&m.commits().length===0,"old epoch ignored");
 check("new-epoch-complete",m.feed(e2,canonical,true)==="accepted"&&m.commits().length===1,"new epoch independently parsed");
 m=model();e=m.connect();check("malformed",m.feed(e,"{",true)==="invalid"&&m.commits().length===0,"reject malformed final JSON");
 m=model();e=m.connect();check("wrong-rpc-id",m.feed(e,JSON.stringify({...f.canonical_response,id:2}),true)==="invalid"&&m.commits().length===0,"reject mismatched response");
 m=model();e=m.connect();check("oversize-latched",m.feed(e," ".repeat(cap+1),false)==="oversize"&&m.feed(e,canonical,true)==="rejected"&&m.commits().length===0,"reject continuation after overflow");
 e2=m.connect();check("overflow-recovery-new-epoch",m.feed(e2,canonical,true)==="accepted"&&m.commits().length===1,"reset only on new model connection");
 return {fixture_cap_ascii_chars:cap,scope:"Synthetic ASCII complete-message accumulator with connection epochs; not a WebSocket implementation, parser conformance test, production limit, or thermal control test.",cases:results,passed:results.filter(r=>r.pass).length,total:results.length};
}
const f=JSON.parse(fs.readFileSync(path.join(__dirname,"../research/fixtures/moonraker-response-lengths.json"),"utf8"));
console.log(JSON.stringify(runTests(f),null,2));
