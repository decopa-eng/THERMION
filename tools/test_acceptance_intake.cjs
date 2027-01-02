"use strict";
const assert=require("node:assert/strict");
const {RULES,sha}=require("./check_optimization_intake.cjs");
const {expectedRubric,verifyRubric,route}=require("./check_acceptance_intake.cjs");
const clone=x=>structuredClone(x);
const rubric=expectedRubric();
function fixture(id){
 const rule=RULES[id], files=new Map();
 const entries=(roles,prefix)=>Object.fromEntries(roles.map(role=>{
  const file=prefix+"-"+role+".dat",raw=Buffer.from("SYNTHETIC TEST "+file);
  files.set(file,raw);return [role,{file,bytes:raw.length,sha256:sha(raw)}];
 }));
 const shared=entries(rule.shared,"shared");
 function side(name,commit,number){
  return {commit,run_id:number,job_id:number,profile_sha256:shared.feature_manifest.sha256,
   toolchain_sha256:shared.toolchain_manifest.sha256,artifacts:entries(rule.side,name),...(rule.runtime?
    {workload_sha256:shared.workload_manifest.sha256,bench_sha256:shared.bench_scope.sha256,
     instrumentation_sha256:shared.instrumentation_manifest.sha256,board_id:"synthetic-board",scenario_ids:["startup","idle"]}:{})};
 }
 const data={schema_version:1,scope:"UNREVIEWED_PRODUCT_EVIDENCE_INTAKE_ONLY",checkpoint:id,
  stages:rule.stages,change_id:"synthetic-change",shared,baseline:side("baseline","a".repeat(40),"1"),candidate:side("candidate","b".repeat(40),"2")};
 const describe=s=>({source_commit:s.commit,source_tree:"c".repeat(40),run_id:s.run_id,job_id:s.job_id,
  feature_profile_sha256:s.profile_sha256,toolchain_sha256:s.toolchain_sha256,...(rule.runtime?
   {workload_sha256:s.workload_sha256,bench_sha256:s.bench_sha256,instrumentation_sha256:s.instrumentation_sha256,
    board_id:s.board_id,scenario_ids:s.scenario_ids}:{})});
 const context={schema_version:1,scope:"UNREVIEWED_EXACT_SCOPE_DECLARATION_ONLY",checkpoint:id,
  evidence_class:rule.runtime?"DECLARED_PRODUCT_RUNTIME_NOT_VERIFIED":"DECLARED_PRODUCT_STATIC_NOT_VERIFIED",
  profile_class:"DECLARED_ACTUAL_PRODUCT_NOT_ADMITTED_BY_TOOL",baseline:describe(data.baseline),candidate:describe(data.candidate)};
 return {data,context,reader:name=>files.get(name)};
}
let positive=0,negative=0;
for(const id of Object.keys(RULES)){
 const f=fixture(id),out=route(f.data,f.reader,f.context,rubric);
 assert.equal(out.checkpoint,id);assert.equal(out.status,"OPEN_REVIEW_REQUIRED");
 for(const k of ["physical_operation_authorized","independent_acceptance","product_acceptance","checkpoint_closed",
  "actual_device_measurement_verified","actual_workload_equivalence_verified","source_provenance_verified","release_authorized"])assert.equal(out[k],false);
 positive++;
 for(const mutate of [
  c=>c.profile_class="FIXTURE", c=>c.evidence_class="SDK_LINUX",c=>c.scope="ACCEPTED",
  c=>c.candidate.source_commit="0".repeat(40),c=>c.candidate.source_tree="main",c=>c.candidate.job_id="3",
  c=>c.candidate.feature_profile_sha256="f".repeat(64),c=>c.candidate.toolchain_sha256="f".repeat(64),
  c=>c.product_acceptance=true,
  ...(RULES[id].runtime?[c=>c.candidate.workload_sha256="f".repeat(64),c=>c.candidate.bench_sha256="f".repeat(64),
   c=>c.candidate.instrumentation_sha256="f".repeat(64),c=>c.candidate.board_id="foreign",c=>c.candidate.scenario_ids=["idle"]]:[])
 ]){
  const c=clone(f.context);mutate(c);assert.throws(()=>route(f.data,f.reader,c,rubric));negative++;
 }
}
for(const mutate of [
 r=>r.optimization.pop(),r=>r.optimization[0].status="PASS",r=>r.optimization[0].limits=100,
 r=>r.acceptance_domains.pop(),r=>r.acceptance_domains[0].requirements.pop(),r=>r.acceptance_domains[0].safety_candidates.pop(),
 r=>r.acceptance_domains[0].status="PASS",r=>r.acceptance_domains[0].profile="FIXTURE",
 r=>r.original_counts.optimization_complete++,r=>r.original_counts.formal_product_accepted++,
 r=>r.physical_operation_authorized=true,r=>r.source_inputs["tools/check_optimization_intake.cjs"]="0".repeat(64)
]){
 const copy=clone(rubric);mutate(copy);assert.throws(()=>verifyRubric(copy));negative++;
}
console.log("THERMION_ACCEPTANCE_INTAKE_TESTS "+JSON.stringify({synthetic_positive:positive,rejected:negative,
 scope:"SYNTHETIC_ENVELOPE_AND_SCOPE_TESTS_ONLY",product_acceptance:false,actual_device_measurement:false}));
