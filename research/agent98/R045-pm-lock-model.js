"use strict";
// Original abstract lock-residency model. No SDK calls, physical timing, or power control.
function study(){
 const N=8,iv=[];for(let a=0;a<N;a++)for(let b=a+1;b<=N;b++)iv.push([a,b]);
 const totals={histories:0,slots:0,correctHigh:0,correctAPBOnly:0,correctFree:0,booleanHigh:0,booleanAPBOnly:0,booleanFree:0,falseLowSlots:0,falseFreeSlots:0,falseLowHistories:0,falseFreeHistories:0,doubleCountSlots:0,radioOnlyFalseFreeSlots:0,radioOnlyFalseFreeHistories:0};
 const byMask={};const pop=x=>{let n=0;while(x){n+=x&1;x>>>=1}return n};
 const bits=([a,b])=>((1<<b)-1)^((1<<a)-1);
 for(const A of iv)for(const B of iv)for(let radio=0;radio<256;radio++){
  let count=0,flag=false,low=0,free=0,rf=0,actualHigh=0,actualAPB=0,actualFree=0;
  for(let i=0;i<N;i++){
   // Same logical CPU-max lock, sequential releases before acquisitions at boundary.
   for(const [a,b] of [A,B])if(b===i){count--;flag=false}
   for(const [a,b] of [A,B])if(a===i){count++;flag=true}
   if(count<0||count>2)throw Error("lock count");
   const active=Number(A[0]<=i&&i<A[1])+Number(B[0]<=i&&i<B[1]);if(count!==active)throw Error("independent ownership");
   const r=!!(radio&(1<<i)),high=count>0;
   actualHigh+=high;actualAPB+=!high&&r;actualFree+=!high&&!r;
   totals.booleanHigh+=flag;totals.booleanAPBOnly+=!flag&&r;totals.booleanFree+=!flag&&!r;
   low+=high&&!flag;free+=high&&!flag&&!r;rf+=high&&!r;
  }
  const u=bits(A)|bits(B);
  if(actualHigh!==pop(u)||actualAPB!==pop(radio&~u)||actualFree!==N-pop(u|radio))throw Error("mask oracle");
  totals.histories++;totals.slots+=N;totals.correctHigh+=actualHigh;totals.correctAPBOnly+=actualAPB;totals.correctFree+=actualFree;
  totals.falseLowSlots+=low;totals.falseFreeSlots+=free;totals.falseLowHistories+=low>0;totals.falseFreeHistories+=free>0;
  totals.doubleCountSlots+=pop(bits(A)&bits(B));totals.radioOnlyFalseFreeSlots+=rf;totals.radioOnlyFalseFreeHistories+=rf>0;
  const k=pop(radio);const d=byMask[k]??={histories:0,high:0,apb:0,free:0};d.histories++;d.high+=actualHigh;d.apb+=actualAPB;d.free+=actualFree;
 }
 if(totals.correctHigh+totals.correctAPBOnly+totals.correctFree!==totals.slots||totals.booleanHigh+totals.booleanAPBOnly+totals.booleanFree!==totals.slots||totals.correctHigh-totals.booleanHigh!==totals.falseLowSlots||totals.booleanFree-totals.correctFree!==totals.falseFreeSlots)throw Error("partition");
 return {slots:N,intervals:iv.length,radioMasks:256,totals,byRadioActiveSlots:byMask};
}
console.log(JSON.stringify(study(),null,2));
