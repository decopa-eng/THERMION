"use strict";
// Original abstract research; no allocator or device implementation.
function run(){
 const fragmentation={layouts:0,comparisons:0,falseFreeTotal:0,falseCrossBoundary:0,byRequest:[],example:null};
 for(let req=1;req<=6;req++){
  let totalFalse=0,crossFalse=0;
  for(let mask=0;mask<4096;mask++){
   const cells=Array.from({length:12},(_,i)=>(mask>>i)&1);
   let runs=[],n=0;
   for(let i=0;i<=12;i++){
    if(i===6||i===12||!cells[i]){runs.push(n);n=0}
    if(i<12&&cells[i])n++;
   }
   const largest=Math.max(...runs),free=cells.reduce((a,b)=>a+b,0);
   let oracle=false;
   for(let start=0;start+req<=12;start++){
    if(start<6&&start+req>6)continue;
    if(cells.slice(start,start+req).every(Boolean))oracle=true;
   }
   if((largest>=req)!==oracle)throw Error("contiguous oracle");
   let cross=0,seq=0;for(const b of cells){seq=b?seq+1:0;cross=Math.max(cross,seq)}
   if(free>=req&&!oracle){totalFalse++;if(req===4&&!fragmentation.example)fragmentation.example={cells,free,largest,request:req}}
   if(cross>=req&&!oracle)crossFalse++;
  }
  fragmentation.byRequest.push({req,layouts:4096,falseFreeTotal:totalFalse,falseCrossBoundary:crossFalse});
  fragmentation.falseFreeTotal+=totalFalse;fragmentation.falseCrossBoundary+=crossFalse;fragmentation.comparisons+=4096;
 }
 fragmentation.layouts=4096;
 const low={histories:0,strictUnder:0,equal:0,maxGap:0,example:null};
 for(let m=0;m<4096;m++){
  const a=[],b=[];for(let i=0;i<3;i++){a.push((m>>(4*i))&3);b.push((m>>(4*i+2))&3)}
  const sumMin=Math.min(...a)+Math.min(...b),joint=Math.min(...a.map((v,i)=>v+b[i]));
  if(sumMin>joint)throw Error("min inequality");
  low.histories++;if(sumMin<joint){low.strictUnder++;if(joint-sumMin>low.maxGap){low.maxGap=joint-sumMin;low.example={a,b,sumMin,joint}}}else low.equal++;
 }
 const queue={arrivalHistories:4096,capacityRuns:0,intervals:0,overflowRuns:0,fullyDrainedLossRuns:0,byCapacity:[],example:null};
 for(const cap of [1,2,4]){
  let over=0,drainedLoss=0,maxDropped=0;
  for(let m=0;m<4096;m++){
   let pending=[],next=0,dropped=0,served=0,backlog=0,oracleDrop=0,oracleServed=0;
   const arrivals=[];
   for(let i=0;i<6;i++){
    const a=(m>>(2*i))&3;arrivals.push(a);
    for(let j=0;j<a;j++){next++;if(pending.length===cap)dropped++;else pending.push(next)}
    if(pending.length){pending.shift();served++}
    oracleDrop+=Math.max(0,backlog+a-cap);
    backlog=Math.min(cap,backlog+a);
    if(backlog){backlog--;oracleServed++}
    if(dropped!==oracleDrop||served!==oracleServed||pending.length!==backlog||next!==dropped+served+pending.length)throw Error("queue conservation");
    queue.intervals++;
   }
   if(dropped){over++;if(!pending.length){drainedLoss++;if(!queue.example)queue.example={cap,arrivals,generated:next,served,dropped,pending:pending.length}}}
   maxDropped=Math.max(maxDropped,dropped);queue.capacityRuns++;
  }
  queue.byCapacity.push({cap,overflowRuns:over,fullyDrainedLossRuns:drainedLoss,maxDropped});queue.overflowRuns+=over;queue.fullyDrainedLossRuns+=drainedLoss;
 }
 const overlap={regions:[{id:"A",free:8,caps:["byte","dma"]},{id:"B",free:6,caps:["byte"]},{id:"C",free:4,caps:["exec"]}],queries:{byte:14,dma:8,exec:4},distinctFree:18,naiveSum:26};
 return {fragmentation,low,queue,overlap};
}
console.log(JSON.stringify(run(),null,2));
