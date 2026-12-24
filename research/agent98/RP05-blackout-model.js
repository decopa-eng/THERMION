"use strict";
// Original dimensionless serialized callback service; no actual SDK execution.
function study(){
 const totals={profiles:0,catchup:0,coalesced:0,catchupLate:0,coalescedLate:0,maxCatchupDelay:0,maxCoalescedDelay:0,checks:0};
 for(let blackout=1;blackout<=16;blackout++)for(let period=1;period<=8;period++)for(let work=1;work<=4;work++)for(let due=1;due<=blackout;due++){
   const arrivals=Array.from({length:Math.floor((due-1)/period)+1},(_,i)=>i*period).filter(t=>t<due);
   const old=arrivals.length;if(!old)throw Error("fixture");
   const full=blackout+old*work-due,one=blackout+work-due;
   let clock=blackout;for(const a of arrivals){if(a>=due)throw Error("order");clock+=work}
   if(clock-due!==full||one>full||full<0||one<0||old!==Math.ceil(due/period))throw Error("oracle");
   const deadline=4;totals.profiles++;totals.catchup+=old;totals.coalesced++;totals.catchupLate+=full>deadline;totals.coalescedLate+=one>deadline;totals.maxCatchupDelay=Math.max(totals.maxCatchupDelay,full);totals.maxCoalescedDelay=Math.max(totals.maxCoalescedDelay,one);totals.checks++;
 }
 return totals;
}
console.log(JSON.stringify(study(),null,2));
