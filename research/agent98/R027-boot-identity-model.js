"use strict";
// Original abstract boot-identity and retained-evidence model; no storage or device operations.
function study(){
 // No actuator operation modeled. "Expose" means making a boot identity available to a hypothetical reviewer.
 // History H contains all externally exposed identities; durable value D is only the last recorded counter.
 const states=["old","new","unknown"], outcomes=["ok","error"], policies=["status_only","readback_only","checked_readback_and_history"];
 const rows=[];
 for(const modulus of [2,4,8,0])for(const durable of [0,1,2,3])for(const high of [0,1,2,3]){
  if(durable>high)continue;
  const history=new Set(Array.from({length:high+1},(_,i)=>modulus?i%modulus:i));
  const candidate=modulus?(durable+1)%modulus:durable+1;
  for(const status of outcomes)for(const readback of states){
   for(const policy of policies){
    const expose=policy==="status_only"?status==="ok":policy==="readback_only"?readback==="new":status==="ok"&&readback==="new"&&!history.has(candidate);
    const reused=history.has(candidate);
    rows.push({modulus,durable,high,candidate,status,readback,policy,expose,reused,falseExposure:expose&&(reused||readback!=="new")});
   }
  }
 }
 const agg={};for(const p of policies){const r=rows.filter(x=>x.policy===p);agg[p]={cases:r.length,exposed:r.filter(x=>x.expose).length,reusedExposed:r.filter(x=>x.expose&&x.reused).length,unverifiedExposed:r.filter(x=>x.expose&&x.readback!=="new").length,unsafeEvidence:r.filter(x=>x.falseExposure).length,first:r.find(x=>x.falseExposure)||null}}
 // Retained request evidence, not a device control policy. Every combination checked against independent truth criterion.
 const retained=[];
 for(const memory of ["lost","retained","unknown"])for(const epoch of ["old","current","unknown"])for(const integrity of ["good","bad","unknown"])for(const fresh of [false,true])for(const explicitReview of [false,true]){
  const eligible=memory==="retained"&&epoch==="current"&&integrity==="good"&&fresh&&explicitReview;
  const weak={retention_only:memory==="retained",integrity_only:memory==="retained"&&integrity==="good",ignore_epoch:memory==="retained"&&integrity==="good"&&fresh&&explicitReview,all_evidence:eligible};
  retained.push({memory,epoch,integrity,fresh,explicitReview,eligible,weak});
 }
 const retainedAgg={};for(const p of Object.keys(retained[0].weak)){retainedAgg[p]={eligible:retained.filter(x=>x.weak[p]).length,falseEligible:retained.filter(x=>x.weak[p]&&!x.eligible).length,first:retained.find(x=>x.weak[p]&&!x.eligible)||null}}
 if(rows.length!==720||retained.length!==108||agg.checked_readback_and_history.unsafeEvidence||retainedAgg.all_evidence.falseEligible)throw Error("invariant");
 return {rows,aggregate:agg,retained,retainedAggregate:retainedAgg};
}
console.log(JSON.stringify(study(),null,2));
