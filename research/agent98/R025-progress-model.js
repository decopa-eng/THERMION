"use strict";
// Original dimensionless scheduling model; not a FreeRTOS emulator.
function study(){
 const rows=[],policies=["spin","yield_same_priority","block_no_inheritance","block_inheritance","periodic_retry"];
 // All work lengths and deadlines are dimensionless integer slots, not device timings.
 for(let hold=1;hold<=8;hold++)for(let medium=0;medium<=8;medium++)for(let deadline=1;deadline<=16;deadline++)for(let retry=2;retry<=5;retry++){
  for(const policy of policies){
   let low=hold,mid=medium,done=null,attempts=0,trace=[];
   for(let t=0;t<deadline;t++){
    if(policy==="spin"||policy==="yield_same_priority"||policy==="periodic_retry"&&t%retry===0){
     attempts++;trace.push("H");if(low===0){done=t+1;break}
    }else if(low===0&&policy.startsWith("block")){
     attempts++;trace.push("H");done=t+1;break
    }else if(low>0&&policy==="block_inheritance"){
     low--;trace.push("L")
    }else if(mid>0){mid--;trace.push("M")}
    else if(low>0){low--;trace.push("L")}
    else trace.push("-");
   }
   let expected=null;
   if(policy==="block_inheritance")expected=hold+1;
   if(policy==="block_no_inheritance")expected=medium+hold+1;
   if(policy==="periodic_retry")expected=Math.ceil((medium+hold)/(retry-1))*retry+1;
   if(done!==(expected!==null&&expected<=deadline?expected:null))throw Error(JSON.stringify({hold,medium,deadline,retry,policy,done,expected,trace}));
   rows.push({hold,medium,deadline,retry,policy,done,attempts,trace:trace.join("")})
  }
 }
 const aggregate=Object.fromEntries(policies.map(p=>[p,{cases:0,completed:0,missed:0,firstMiss:null}]));
 for(const x of rows){const a=aggregate[x.policy];a.cases++;if(x.done!==null)a.completed++;else{a.missed++;a.firstMiss??=x}}
 const retention=[];
 // After a high-priority waiter has departed, compare immediate restoration with
 // retention until remaining held mutexes are released. No new arrivals.
 for(let held=1;held<=3;held++)for(let residual=1;residual<=8;residual++)for(let observer=1;observer<=8;observer++)for(let deadline=1;deadline<=16;deadline++){
   const immediate=observer, retained=held===1?observer:residual+observer;
   retention.push({held,residual,observer,deadline,immediate,retained,additionalMiss:immediate<=deadline&&retained>deadline})
 }
 const retentionSummary={cases:retention.length,additionalMisses:retention.filter(x=>x.additionalMiss).length,first:retention.find(x=>x.additionalMiss)};
 return {aggregate,retentionSummary,rows:rows.length,retentionRows:retention.length,selected:rows.filter(x=>x.hold===3&&x.medium===5&&x.deadline===12&&x.retry===3)};
}
console.log(JSON.stringify(study(),null,2));
