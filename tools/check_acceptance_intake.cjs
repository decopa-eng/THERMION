#!/usr/bin/env node
"use strict";
// S18: review routing only, never qualification or measurement.
const fs=require("node:fs"),path=require("node:path"),assert=require("node:assert/strict");
const {RULES,validate,reader,sha,parseEvidenceJson,readManifest}=require("./check_optimization_intake.cjs");
const ROOT=path.resolve(__dirname,".."), PLAN="spec/POST-REV724-EXECUTION-PLAN.json",
 ROADMAP="spec/PRODUCT-FIRMWARE-ROADMAP.json", RUBRIC="spec/ACCEPTANCE-INTAKE-REV737.json";
const INPUTS=[PLAN,ROADMAP,"spec/PROPOSED-COMPOSITION-REV735.json","spec/INTEGRATED-JOURNEYS-REV736.json",
 "OPTIMIZATION-INTAKE.md","tools/check_optimization_intake.cjs","tools/check_fw03_static.py",
 "tools/check_ram03_samples.cjs","firmware/sdk_wifi_probe/event_loss_audit.py"];
const read=p=>fs.readFileSync(path.join(ROOT,p)),load=p=>parseEvidenceJson(read(p));
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const keys=(o,w,label)=>req(o&&typeof o==="object"&&!Array.isArray(o)&&Object.keys(o).length===w.length&&w.every(k=>Object.hasOwn(o,k)),label+" fields");
const gitsha=s=>typeof s==="string"&&/^[a-f0-9]{40}$/.test(s)&&s!=="0".repeat(40);
const domains=Array.from({length:25},(_,i)=>"AC"+String(i+1).padStart(2,"0"));
const metricDomains={"FW-03":["AC19"],"FW-04":["AC19"],"RAM-03":["AC19"],"RAM-04":["AC18","AC19","AC20"],
 "CPU-03":["AC19"],"CPU-04":["AC19","AC20"],"WIFI-03":["AC17"],"WIFI-04":["AC17","AC18"]};
const semantic={
 "FW-03":["tools/check_fw03_static.py","Supported static artifact subset only; retained provider attribution and exact boot/profile applicability require review."],
 "FW-04":[null,"Repeat build identity and feature-equivalent functional/safety evidence require review."],
 "RAM-03":["tools/check_ram03_samples.cjs","Declared sample comparison only; matched capability pools, task identity and provenance require review."],
 "RAM-04":[null,"Simultaneous peak residency, allocation failures, cleanup and conditional provider lifetimes require review."],
 "CPU-03":[null,"Counter validity, compared latency/cycles and instrumentation cost require review."],
 "CPU-04":[null,"Deadline contract, jitter, loss/stress and independent protection require review."],
 "WIFI-03":[null,"Matched RF/workload context, useful delivery/loss/RTT/reconnect and resources require review."],
 "WIFI-04":["firmware/sdk_wifi_probe/event_loss_audit.py","Partial event evidence audit only; adverse sessions, cleanup, freshness and local isolation require review."]
};
function expectedRubric(){
 const t=load(PLAN).trace_register,r=load(ROADMAP);
 assert.deepEqual(t.optimization.map(x=>x.id),Object.keys(RULES));
 assert.deepEqual(t.acceptance_domains.map(x=>x.id),domains);
 for(const [k,n] of [["tasks",342],["requirements",89],["safety",14]]){
  req(t[k].length===n&&new Set(t[k].map(x=>x.id)).size===n,k+" coverage");
 }
 req(r.tasks.length===342&&r.requirements.length===89,"roadmap coverage");
 const nrs=new Set(),safs=new Set(),tasks=new Set();
 const acceptance_domains=t.acceptance_domains.map(d=>{
  const id=d.id,taskId="THM-WP-AC-"+id.slice(2),task=t.tasks.find(x=>x.id===taskId);
  req(task&&task.status==="NOT_ACCEPTED"&&d.status==="NOT_ACCEPTED","open "+id);
  const nr=t.requirements.filter(x=>x.original_ac===id).map(x=>x.id).sort();
  assert.deepEqual(nr,[...task.requirement_candidates].sort());
  const saf=[...task.safety_candidates].sort();
  nr.forEach(x=>nrs.add(x));saf.forEach(x=>{req(t.safety.some(s=>s.id===x&&s.actual_acceptance===false),"safety "+x);safs.add(x)});
  // Candidate links do not assert applicability or task completion.
  const linked=t.tasks.filter(x=>x.requirement_candidates.some(y=>nr.includes(y))||x.safety_candidates.some(y=>saf.includes(y))).map(x=>x.id).sort();
  linked.forEach(x=>tasks.add(x));
  return {id,original:d.original,formal_task:taskId,requirements:nr,safety_candidates:saf,
   related_task_candidates:linked,gate_ids:task.product_gate_ids,separate_operation_gate_ids:task.separate_operation_gate_ids,
   profile:"EXACT_ACTUAL_PRODUCT_PROFILE_NOT_ADMITTED",qualified_step:d.qualified_step,status:"OPEN_NOT_ACCEPTED"};
 });
 req(nrs.size===89&&safs.size===14,"NR/SAF coverage");
 const optimization=t.optimization.map(x=>{
  req(x.status==="OPEN","open "+x.id);const rule=RULES[x.id];
  return {id:x.id,obligation:x.obligation,status:"OPEN",qualified_step:x.qualified_step,route:rule.stages,
   required_shared_roles:rule.shared,required_per_side_roles:rule.side,
   evidence_class:rule.runtime?"DECLARED_PRODUCT_RUNTIME_NOT_VERIFIED":"DECLARED_PRODUCT_STATIC_NOT_VERIFIED",
   matching:["feature_manifest","toolchain_manifest","source_tree_per_commit",...(rule.runtime?
    ["workload_manifest","bench_scope","instrumentation_manifest","board_id","scenario_ids"]:[])],
   acceptance_domains:metricDomains[x.id],semantic_intake:{checker:semantic[x.id][0],boundary:semantic[x.id][1]},
   independent_review_required:true,limits:null};
 });
 return {schema_version:1,revision:737,scope:"REVIEW_ROUTING_ONLY_NO_ACCEPTANCE",
  source_inputs:Object.fromEntries(INPUTS.map(p=>[p,sha(read(p))])),
  original_counts:{optimization_complete:8,optimization_total:16,optimization_open:8,
   acceptance_domains:25,task_count:342,requirement_count:89,safety_count:14,formal_product_accepted:0},
  optimization,acceptance_domains,
  unlinked_original_task_routes:t.tasks.filter(x=>!tasks.has(x.id)).map(x=>({id:x.id,disposition:x.disposition,final_evidence_step:x.final_evidence_step})),
  task_candidates_routed:tasks.size,product_acceptance:false,independent_acceptance:false,
  actual_device_measurement:false,physical_operation_authorized:false,release_authorized:false};
}
function verifyRubric(data){assert.deepEqual(data,expectedRubric(),"original obligation/profile/scope drift")}
// The caller's scope sidecar is a declaration, not an authenticity attestation.
function route(bundle,readArtifact,context,rubric){
 verifyRubric(rubric);
 const envelope=validate(bundle,readArtifact),item=rubric.optimization.find(x=>x.id===bundle.checkpoint),runtime=RULES[item.id].runtime;
 keys(context,["schema_version","scope","checkpoint","evidence_class","profile_class","baseline","candidate"],"route");
 req(context.schema_version===1&&context.scope==="UNREVIEWED_EXACT_SCOPE_DECLARATION_ONLY"&&context.checkpoint===item.id&&
  context.evidence_class===item.evidence_class&&context.profile_class==="DECLARED_ACTUAL_PRODUCT_NOT_ADMITTED_BY_TOOL","evidence tier/profile/checkpoint");
 for(const name of ["baseline","candidate"]){
  const s=context[name],b=bundle[name];
  keys(s,["source_commit","source_tree","run_id","job_id","feature_profile_sha256","toolchain_sha256",...(runtime?
   ["workload_sha256","bench_sha256","instrumentation_sha256","board_id","scenario_ids"]:[])],name);
  req(gitsha(s.source_commit)&&gitsha(s.source_tree)&&s.source_commit===b.commit&&s.run_id===b.run_id&&
   s.job_id===b.job_id&&s.feature_profile_sha256===b.profile_sha256&&s.toolchain_sha256===b.toolchain_sha256,name+" source/profile identity");
  if(runtime){
   for(const field of ["workload_sha256","bench_sha256","instrumentation_sha256","board_id"])req(s[field]===b[field],name+" "+field);
   req(Array.isArray(s.scenario_ids)&&JSON.stringify([...s.scenario_ids].sort())===JSON.stringify([...b.scenario_ids].sort()),name+" scenario identity");
  }
 }
 if(context.baseline.source_commit===context.candidate.source_commit)
  req(context.baseline.source_tree===context.candidate.source_tree,"same commit different tree");
 return {scope:rubric.scope,checkpoint:item.id,status:"OPEN_REVIEW_REQUIRED",route:item.route,acceptance_domains:item.acceptance_domains,
  semantic_intake:item.semantic_intake,byte_envelope:envelope,declared_scope_matched:true,
  actual_workload_equivalence_verified:false,actual_device_measurement_verified:false,source_provenance_verified:false,
  checkpoint_closed:false,product_acceptance:false,physical_operation_authorized:false,independent_acceptance:false,release_authorized:false};
}
if(require.main===module){
 const args=process.argv.slice(2),rubric=load(RUBRIC);verifyRubric(rubric);
 if(!args.length)console.log("THERMION_ACCEPTANCE_INTAKE "+JSON.stringify({rubric_sha256:sha(read(RUBRIC)),...rubric.original_counts,
   routed_task_candidates:rubric.task_candidates_routed,unlinked_task_routes:rubric.unlinked_original_task_routes.length,
   actual_device_measurement:false,product_acceptance:false,scope:rubric.scope}));
 else {req(args.length===3,"usage: check_acceptance_intake.cjs manifest.json artifact-directory context.json");
  console.log(JSON.stringify(route(readManifest(args[0]),reader(args[1]),readManifest(args[2]),rubric),null,2))}
}
module.exports={expectedRubric,verifyRubric,route};
