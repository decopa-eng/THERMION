"use strict";
// Original research-only metadata preflight. No artifact content, review authority, measurement or product acceptance verification.
const rules = {
  "FW-03": [
    "build-manifests",
    "linked-images",
    "linker-maps",
    "partition-context",
    "section-provider-attribution"
  ],
  "FW-04": [
    "repeat-build-receipt",
    "feature-regression",
    "artifact-identity",
    "image-fit-review"
  ],
  "RAM-03": [
    "heap-capability-trace",
    "largest-block-trace",
    "stack-watermarks",
    "instrumentation-comparison"
  ],
  "RAM-04": [
    "scenario-coverage",
    "peak-residency",
    "allocation-failure-cleanup",
    "deadline-observations",
    "vfs-finding-disposition"
  ],
  "CPU-03": [
    "counter-timebase-validation",
    "task-identity",
    "clock-residency",
    "instrumentation-comparison",
    "execution-latency-distribution"
  ],
  "CPU-04": [
    "approved-deadline-contract",
    "stress-scenario-coverage",
    "deadline-jitter",
    "fault-response",
    "functional-regression"
  ],
  "WIFI-03": [
    "controlled-rf-profile",
    "offered-workload",
    "useful-delivery-loss-rtt",
    "reconnect-observations",
    "cpu-heap-observations"
  ],
  "WIFI-04": [
    "adverse-network-scenarios",
    "freshness-authority",
    "resource-lifetime",
    "local-control-continuity",
    "fault-response"
  ]
};
function preflight(r,rules){
 const errors=[], add=(s)=>errors.push(s);
 const hex=(v,n)=>typeof v==="string"&&v.length===n&&/^[0-9a-f]+$/.test(v)&&!/^0+$/.test(v);
 const id=v=>typeof v==="string"&&v.trim().length>0;
 const path=v=>id(v)&&!v.startsWith("/")&&!/[:\\]/.test(v)&&v.split("/").every(s=>s!==""&&s!=="."&&s!=="..");
 if(!r||typeof r!=="object"||Array.isArray(r))return {readyForManualReview:false,errors:["invalid envelope"],admitted:false};
 const required=Object.prototype.hasOwnProperty.call(rules,r.checkpoint)?rules[r.checkpoint]:null;
 if(!required)add("unknown checkpoint");
 if(r.schema!==1)add("schema");
 if(r.tier!==(typeof r.checkpoint==="string"&&r.checkpoint.startsWith("FW-")?"complete-product-link":"matched-target-runtime"))add("evidence tier");
 if(r.origin!=="independent-implementation")add("origin");
 if(!id(r.independentReviewRef))add("independent review reference");
 if(!id(r.applicableSafetyReviewRef))add("applicable safety review reference");
 if(!id(r.authorizationRef))add("authorization reference");
 for(const p of ["baseline","candidate"]){
  const x=r[p];if(!x||typeof x!=="object"){add(p);continue}
  if(!hex(x.commit,40))add(p+" commit");
  for(const k of ["buildManifest","featureManifest","workloadManifest","environmentManifest"])if(!hex(x[k],64))add(p+" "+k);
 }
 if(r.baseline&&r.candidate){
  for(const k of ["featureManifest","workloadManifest","environmentManifest"])if(r.baseline[k]!==r.candidate[k])add("unmatched "+k);
 }
 if(!id(r.comparisonDescription))add("comparison description");
 if(!Array.isArray(r.artifacts))add("artifact list");
 else{
  const seen=new Set();
  for(const a of r.artifacts){
   if(!a||typeof a!=="object"||!id(a.role)||!path(a.path)||!hex(a.sha256,64)){add("artifact metadata");continue}
   if(seen.has(a.role))add("duplicate artifact role");
   seen.add(a.role);
  }
  if(required)for(const role of required)if(!seen.has(role))add("missing "+role);
 }
 return {readyForManualReview:errors.length===0,errors,admitted:false};
}
function selftest(rules,preflight){
 let positive=0,negative=0;
 const copy=x=>JSON.parse(JSON.stringify(x));
 for(const [checkpoint,roles] of Object.entries(rules)){
  const p={commit:"a".repeat(40),buildManifest:"b".repeat(64),featureManifest:"c".repeat(64),workloadManifest:"d".repeat(64),environmentManifest:"e".repeat(64)};
  const r={schema:1,checkpoint,tier:checkpoint.startsWith("FW-")?"complete-product-link":"matched-target-runtime",origin:"independent-implementation",independentReviewRef:"SYNTHETIC",applicableSafetyReviewRef:"SYNTHETIC",authorizationRef:"SYNTHETIC",baseline:p,candidate:{...p,commit:"f".repeat(40)},comparisonDescription:"SYNTHETIC matched metadata only",artifacts:roles.map(role=>({role,path:"synthetic/"+role+".json",sha256:"a".repeat(64)}))};
  const ok=preflight(r,rules);if(!ok.readyForManualReview||ok.admitted)throw Error(checkpoint+" valid shape");positive++;
  const mutations=[
   x=>x.tier="isolated-et-rel",x=>x.origin="reference-firmware",x=>delete x.independentReviewRef,x=>delete x.authorizationRef,x=>delete x.applicableSafetyReviewRef,x=>x.candidate.featureManifest="f".repeat(64),x=>x.candidate.workloadManifest="f".repeat(64),x=>x.candidate.environmentManifest="f".repeat(64),x=>x.baseline.commit="bad",x=>x.candidate.buildManifest="0".repeat(64),x=>x.artifacts[0].sha256="bad",x=>x.artifacts[0].path="../escape",x=>x.artifacts.push(x.artifacts[0]),x=>delete x.comparisonDescription,x=>x.schema=2,
   ...roles.map(role=>x=>x.artifacts=x.artifacts.filter(a=>a.role!==role))
  ];
  for(const mutate of mutations){const v=copy(r);mutate(v);const result=preflight(v,rules);if(result.readyForManualReview||result.admitted)throw Error(checkpoint+" rejected shape");negative++;}
 }
 for(const invalid of [null,[],{}, {checkpoint:"__proto__"}, {checkpoint:"FW-99"}]){const result=preflight(invalid,rules);if(result.readyForManualReview||result.admitted)throw Error("invalid envelope");negative++}
 return {positive,negative,total:positive+negative,admissions:0};
}
if (typeof module !== "undefined") module.exports={rules,preflight,selftest};
if (typeof require !== "undefined" && require.main===module) console.log(JSON.stringify(selftest(rules,preflight),null,2));
