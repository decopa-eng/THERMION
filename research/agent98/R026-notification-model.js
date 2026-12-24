"use strict";
// Original abstract notification and acknowledgement model; no real task or device operations.
function traffic(){
 const policies=["shared_drop_new","shared_overwrite_oldest","reserved_fault_priority"];
 const result=Object.fromEntries(policies.map(p=>[p,{histories:0,faultHistories:0,faultLossHistories:0,faultPendingHistories:0,faultGenerated:0,faultDelivered:0,faultDropped:0,faultPending:0,normalDropped:0,firstFaultLoss:null}]));
 for(let h=0;h<3**8;h++){
  let v=h;const arrivals=Array.from({length:8},()=>{let a=["none","normal","fault"][v%3];v=Math.floor(v/3);return a});
  for(const p of policies){
   let q=[],gen=[],done=[],lost=[];
   for(let slot=0;slot<4;slot++){
    for(let j=0;j<2;j++){
     const id=slot*2+j,k=arrivals[id];if(k==="none")continue;
     const event={id,k};gen.push(event);
     if(p==="reserved_fault_priority"&&k==="normal"&&q.some(x=>x.k==="normal"))lost.push(event);
     else if(q.length<2)q.push(event);
     else if(p==="shared_overwrite_oldest"){lost.push(q.shift());q.push(event)}
     else if(p==="reserved_fault_priority"&&k==="fault"&&q.some(x=>x.k==="normal")){lost.push(q.splice(q.findIndex(x=>x.k==="normal"),1)[0]);q.push(event)}
     else lost.push(event);
    }
    if(slot%2===1&&q.length){const i=p==="reserved_fault_priority"?Math.max(0,q.findIndex(x=>x.k==="fault")):0;done.push(q.splice(i,1)[0])}
    const ids=[...q,...done,...lost].map(x=>x.id).sort((a,b)=>a-b);
    if(ids.join()!==gen.map(x=>x.id).join()||q.length>2)throw Error("identity conservation");
   }
   const n=a=>a.filter(x=>x.k==="fault").length;
   const a=result[p];a.histories++;a.faultHistories+=Number(n(gen)>0);a.faultLossHistories+=Number(n(lost)>0);a.faultPendingHistories+=Number(n(q)>0);a.faultGenerated+=n(gen);a.faultDelivered+=n(done);a.faultDropped+=n(lost);a.faultPending+=n(q);a.normalDropped+=lost.length-n(lost);
   if(n(lost)&&!a.firstFaultLoss)a.firstFaultLoss={arrivals,generated:gen,delivered:done,dropped:lost,pending:q};
  }
 }
 for(const a of Object.values(result))if(a.faultGenerated!==a.faultDelivered+a.faultDropped+a.faultPending)throw Error("aggregate");
 return result
}
function acknowledgement(){
 const rows=[];
 for(let n=1;n<=5;n++)for(const modulus of [0,2,4,8])for(const policy of ["unconditional","token_equal","identity_equal"]){
  let total=0,clearedNewer=0,clearedSame=0,noClear=0,witness=null;
  for(let snap=0;snap<=n;snap++)for(let ack=snap;ack<=n;ack++){
   // One publication per writer step. Snapshot and ack are indivisible abstract operations.
   // All publications supersede the pending generation, not individual event log records.
   let pending=ack>0,observed=snap>0;
   const token=g=>modulus?g%modulus:g;
   const clear=pending&&observed&&(policy==="unconditional"||(policy==="token_equal"?token(snap)===token(ack):snap===ack));
   total++;
   if(clear&&snap!==ack){clearedNewer++;witness??={snap,ack,snapshotToken:token(snap),currentToken:token(ack)}}
   else if(clear)clearedSame++;else noClear++;
  }
  if(total!==(n+1)*(n+2)/2||total!==clearedNewer+clearedSame+noClear||policy==="identity_equal"&&clearedNewer)throw Error("ack partition");
  rows.push({n,modulus,policy,total,clearedNewer,clearedSame,noClear,witness});
 }
 // Exact counterexample across reset: epoch 0 generation 1 read, epoch 1 generation 1 pending.
 const resetWitness={observed:{epoch:0,generation:1},pending:{epoch:1,generation:1},tokenOnlyClears:true,epochAndIdentityClears:false};
 return {rows,total:rows.reduce((a,r)=>a+r.total,0),resetWitness}
}
console.log(JSON.stringify({traffic:traffic(),acknowledgement:acknowledgement()},null,2));
