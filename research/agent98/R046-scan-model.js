"use strict";
// Original dimensionless opportunity and single-generation ownership model. Not SDK or device behavior.
function study(){
 const schedule=[];let checks=0;
 for(let busy=1;busy<=8;busy++)for(let gap=0;gap<=8;gap++)for(let L=1;L<=8;L++){
  const period=busy+gap,H=4*period;let feasible=0,first=null,collisions=0;
  for(let t=0;t+L<=H;t++){let ok=true;for(let k=0;k<L;k++)if((t+k)%period<busy){ok=false;break}if(ok){feasible++;if(first===null)first=t}else collisions++}
  const expected=4*Math.max(0,gap-L+1);
  if(feasible!==expected||first!==(gap>=L?busy:null)||feasible+collisions!==Math.max(0,H-L+1))throw Error("schedule oracle");
  schedule.push({busy,gap,L,H,feasible,first,collisions});checks+=3;
 }
 const cleanup={cases:0,partialReadOnlyResidual:0,partialReadOnlyCases:0,clearSuccessResidual:0,clearSuccessCases:0,clearFailureUnresolvedCases:0,clearFailureUnresolvedRecords:0};
 for(let n=0;n<=32;n++)for(let k=0;k<=n;k++){
  const records=Array.from({length:n},(_,i)=>i);for(let i=0;i<k;i++)records.shift();
  if(records.length!==n-k)throw Error("record count");checks++;
  cleanup.cases++;cleanup.partialReadOnlyResidual+=records.length;cleanup.partialReadOnlyCases+=records.length>0;
  cleanup.clearSuccessCases++;cleanup.clearSuccessResidual+=0;
  cleanup.clearFailureUnresolvedCases+=records.length>0;cleanup.clearFailureUnresolvedRecords+=records.length;
 }
 if(cleanup.cases!==561||cleanup.partialReadOnlyResidual!==5984||cleanup.partialReadOnlyCases!==528)throw Error("cleanup oracle");
 return {scheduleProfiles:schedule.length,feasibleProfiles:schedule.filter(x=>x.feasible>0).length,noOpportunityProfiles:schedule.filter(x=>x.feasible===0).length,zeroGapProfiles:schedule.filter(x=>x.gap===0).length,checks,cleanup,schedule};
}
console.log(JSON.stringify(study(),null,2));
