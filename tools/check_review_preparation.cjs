#!/usr/bin/env node
"use strict";
const fs=require("node:fs"),path=require("node:path"),crypto=require("node:crypto"),cp=require("node:child_process");
const root=path.join(__dirname,".."),read=p=>fs.readFileSync(path.join(root,p),"utf8"),j=p=>JSON.parse(read(p)),clone=x=>JSON.parse(JSON.stringify(x));
const uniq=a=>new Set(a).size===a.length,same=(a,b)=>Array.isArray(a)&&Array.isArray(b)&&uniq(a)&&a.length===b.length&&a.every(x=>b.includes(x)),eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const m=j("CURRENT-PROJECT.json"),f=j("spec/review/MANIFEST.json"),d=j("spec/review/DECISIONS.json"),c=j("spec/review/CONTRACT-CANDIDATE.json");
const s=j("spec/neutral/BEHAVIORAL-SPECIFICATION.json"),r=j("spec/neutral/RISK-REGISTER.json"),v=j("spec/neutral/VERIFICATION-PLAN.json"),g=j("spec/MODULE-GRAPH.json"),p=j("spec/MODULE-PORTS.json"),wf=j("WF01-RECEIPT.json");
const expected={REQUIREMENT:s.requirements.map(x=>x.id),SAFETY:s.safety_requirements.map(x=>x.id),FEATURE:s.features.map(x=>x.id),OPEN_DECISION:s.decisions.map(x=>x.id),RISK:r.risks.map(x=>x.id),MODULE:g.modules.map(x=>x.id),PORT:p.bindings.map((x,i)=>"BIND-"+String(i+1).padStart(2,"0"))};
const candidatePaths=["spec/neutral/BEHAVIORAL-SPECIFICATION.json","spec/neutral/RISK-REGISTER.json","spec/neutral/BEHAVIORAL-SPECIFICATION.md","spec/neutral/RISK-REGISTER.md"];
const reviewerPaths=["spec/neutral/VERIFICATION-PLAN.json","spec/WF01-SOURCE-TRACE.json","spec/WF02-REVIEW-SUBMISSION.md"];
function check(m,f,d,c){
 const errors=[],err=x=>errors.push(x);
 if(m.next.stage!=="WF-02"||m.wf02?.status!=="REVIEW_PREPARATION_ONLY"||m.wf02?.independent_review!==false||m.wf02?.approved_export!==false||f.status!=="REVIEW_PREPARATION_ONLY"||d.status!=="PENDING_INDEPENDENT_REVIEW"||c.status!=="CANDIDATE_REVIEW_ONLY")err("stage or status");
 if([m.authority.independent_review,m.authority.product_implementation_admitted,m.authority.physical_operation_authorized,f.approved_export,f.independent_review,f.product_implementation_admitted,f.physical_operation_authorized,c.approved_export,d.admission.approved,d.admission.physical_authorization].some(x=>x!==false))err("false approval");
 if([d.role.reviewer,d.role.reviewer_exposure_attestation,d.role.implementer,d.role.implementer_exposure_attestation,d.admission.review_receipt,d.admission.approved_subset].some(x=>x!==null))err("invented attestation or export");
 if(d.decision_count!==249||m.wf02.decision_rows!==249||d.decisions.length!==249||!uniq(d.decisions.map(x=>x.type+":"+x.id)))err("decision count");
 for(const [k,ids] of Object.entries(expected))if(!same(d.decisions.filter(x=>x.type===k).map(x=>x.id),ids))err("coverage "+k);
 if(d.decisions.some(x=>x.disposition!=="PENDING_INDEPENDENT_REVIEW"||x.rationale!==null||x.evidence!==null||!x.question))err("false decision");
 if(!same(f.pinned_candidates.map(x=>x.path),candidatePaths)||!same(f.reviewer_only.map(x=>x.path),reviewerPaths)||f.pinned_candidates.some(x=>x.access!=="REVIEW_CANDIDATE_NOT_ADMITTED")||f.reviewer_only.some(x=>x.access!=="REVIEWER_ONLY_NEVER_WHOLESALE_EXPORT"))err("candidate allowlist boundary");
 if(f.derived_candidate!=="spec/review/CONTRACT-CANDIDATE.json"||f.decision_matrix!=="spec/review/DECISIONS.json"||f.input_commit!==d.candidate_baseline||f.verified_prior_blobs!==6)err("packet identity");
 if(!eq(c.modules,g.modules.map(x=>({id:x.id,responsibility:x.role,public_dependencies:x.public_deps,private_dependencies:x.private_deps}))))err("module graph");
 if(!eq(c.bindings,p.bindings.map((x,i)=>({record:i+1,id:x.id,provider:x.provider,consumers:x.consumers,profiles:x.profiles,kind:x.kind,obligation:x.contract}))))err("port identity");
 if(!eq(c.profiles,g.profiles)||c.profiles.host_mock.hardware_outputs!==false||c.profiles.target_mock.hardware_outputs!==false||!c.profile_interpretation?.includes("superset"))err("profile scope");
 if(!eq(c.verification_objectives,v.requirement_test_objectives)||c.source_spec_revision!==s.revision)err("verification candidate");
 if(/"source_packages"|"explicit_finding_ids"|"source_package_ids"|research\/|github\.com|DragonBreath|DragonCore|EmberCore|EmberBase|GPIO\s*\d+|0x[0-9a-f]+/i.test(JSON.stringify(c)))err("restricted content pattern in contract candidate");
 if(f.sdk_disposition.status!=="EXISTING_BOUNDED_EVIDENCE_REUSABLE")err("sdk evidence promotion");
 if(f.revision!=="03"||!same(f.sdk_disposition.evidence.map(x=>x.path),["research/agent02/components-r026-evidence.json","research/agent98/R062-final-receipt-verification.md","WF03-LINK-RECEIPT.json","WF03-REPRO-RECEIPT.json"]))err("SDK evidence coverage");
 const q=f.sdk_disposition.findings;
 if(!q||q.sdk_only_final_link!==true||q.effective_cpp_standard!=="gnu++23"||q.normalized_config_differences!==5||q.non_libc_named_differences!==0||q.copied_elf_same_path_equal!==true||q.raw_link_identity_verified!==false||q.read_only_parser_checks!==12||q.product_link_accepted!==false||q.product_reproducibility_accepted!==false)err("SDK evidence interpretation");
 if(m.wf03?.product_link_accepted!==false||m.wf03?.reproducibility?.product_reproducibility_accepted!==false||m.wf03?.reproducibility?.raw_link_identity_verified!==false)err("SDK product or raw identity promotion");
 return errors;
}
const st=j("spec/review/SAFETY-TRACE.json");
const safetyIds=s.safety_requirements.map(x=>x.id);
const requiredPrimary=[["02-01","02-03"],["06-04"],["06-04"],["07-05"],["07-05"],["07-05"],["06-01","06-03"],["03-02","08-04"],["11-03","13-01"],["07-02","07-03"],["08-01","08-02","08-04"],["14-02","15-03"],["02-02","07-04"],["02-02","07-04"]];
const requiredScenarios=[["RESET","PRE_APP"],["OPEN","OPEN_RECOVERY"],["SHORT","SHORT_RECOVERY"],["PTC_LIMIT","PTC_INVALID"],["CHAMBER_LIMIT","CHAMBER_INVALID"],["INSUFFICIENT_RISE","CONTRADICTION"],["STALE","IMPLAUSIBLE","FILTER"],["WATCHDOG","STARVATION","RESET_REARM"],["POWER_LOSS","PERSISTENCE"],["INTERLOCK","RESIDUAL"],["REGULATION_LOSS","NETWORK_LOSS","COMMIT_RACE"],["UPDATE","CONFIG","FLASH_PRESSURE"],["INDEPENDENT_CUTOFF"],["STUCK_SWITCH","SINGLE_FAULT"]];
function checkSafety(t,f){
 const errs=[],err=x=>errs.push(x);
 if(t.revision!=="01"||t.status!=="DRAFT_REVIEW_REQUIRED"||t.source_spec_revision!==s.revision||t.independent_review!==false||t.physical_operation_authorized!==false)err("safety status");
 if(!f.safety_trace||f.safety_trace.path!=="spec/review/SAFETY-TRACE.json"||f.safety_trace.narrative!=="spec/review/SAFETY-TRACE.md"||f.safety_trace.rows!==14||f.safety_trace.status!=="DRAFT_REVIEW_REQUIRED"||!same(t.rows.map(x=>x.safety_id),safetyIds))err("safety coverage");
 const scenarios=t.rows.flatMap(x=>x.scenario_objectives);
 if(!uniq(scenarios.map(x=>x.id))||scenarios.length!==f.safety_trace?.scenario_objectives)err("scenario identity");
 for(const x of t.rows){
  const i=safetyIds.indexOf(x.safety_id),n=String(i+1).padStart(2,"0"),original=s.safety_requirements[i];if(i<0){err("unknown safety id");continue;}
  const nr=x.primary_requirements.map(id=>s.requirements.find(y=>y.id===id));
  if(!original||x.original_safety_text!==original.requirement||x.task_id!=="THM-WP-SAF-"+n||!v.tasks.some(y=>y.id===x.task_id)||!uniq(x.primary_requirements)||nr.some(y=>!y)||!requiredPrimary[i].every(id=>x.primary_requirements.includes("THM-NR-"+id))||!same(x.direct_domains,[...new Set(nr.filter(Boolean).map(y=>y.ac))]))err("primary trace "+x.safety_id);
  if(x.status!=="DRAFT_REVIEW_REQUIRED"||x.independent_approval!==false||x.physical_evidence!==null||!x.decision_ids.length||x.decision_ids.some(y=>!s.decisions.some(z=>z.id===y))||!x.required_evidence_tiers.some(y=>y.startsWith("QUALIFIED_")))err("evidence boundary "+x.safety_id);
  if(!same(x.scenario_objectives.map(y=>y.id),requiredScenarios[i].map(k=>"SAF-V-"+n+"-"+k))||x.scenario_objectives.some(y=>y.status!=="NOT_EXECUTED"||!y.condition||!y.oracle))err("scenario scope "+x.safety_id);
  if((i===12||i===13)&&!x.required_evidence_tiers.includes("QUALIFIED_PROTECTION"))err("physical protection substitution "+x.safety_id);
 }
 return errs;
}
const errors=check(m,f,d,c).concat(checkSafety(st,f));
const sha=b=>crypto.createHash("sha256").update(b).digest("hex"),gitBlob=b=>crypto.createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex");
const sdkLink=j("WF03-LINK-RECEIPT.json"),sdkRepro=j("WF03-REPRO-RECEIPT.json");
if(sdkLink.status!=="SDK_ONLY_LINK_VERIFIED"||sdkLink.detail_audit.status!=="SDK_DETAIL_EVIDENCE_VERIFIED"||sdkLink.detail_audit.evidence.details.normalized_config_differences.length!==5||sdkLink.detail_audit.evidence.details.normalized_config_differences.some(x=>x.class!=="LIBC_NAMED")||sdkRepro.status!=="COPIED_ELF_SAME_PATH_EQUAL"||sdkRepro.evidence.result.all_elf_equal!==true||sdkRepro.read_only_inspection_refinement.status!=="HOST_PARSER_VERIFIED"||Object.keys(sdkRepro.read_only_inspection_refinement.fixtures).length!==12||!Object.values(sdkRepro.read_only_inspection_refinement.fixtures).every(Boolean))errors.push("SDK receipt consistency");
const pinned=[];
for(const x of [...f.pinned_candidates,...f.reviewer_only,...f.sdk_disposition.evidence.map(y=>({path:y.path,git_blob:y.blob,access:"ANALYST_EVIDENCE_ONLY"}))]){
 const b=fs.readFileSync(path.join(root,x.path));const blob=gitBlob(b);
 if(blob!==x.git_blob)errors.push("candidate changed "+x.path);
 pinned.push({path:x.path,git_blob:blob,sha256:sha(b),bytes:b.length,access:x.access});
}
for(const x of wf.candidate_files){const row=pinned.find(y=>y.path===x.path);if(!row||row.git_blob!==x.git_blob)errors.push("WF01 prior receipt drift "+x.path);}
for(const p of [f.derived_candidate,f.decision_matrix,"spec/review/MANIFEST.json","spec/review/README.md",f.safety_trace.path,f.safety_trace.narrative]){const b=fs.readFileSync(path.join(root,p));pinned.push({path:p,git_blob:gitBlob(b),sha256:sha(b),bytes:b.length,access:"REVIEW_PREPARATION_ONLY"});}
const agents=read("AGENTS.md"),hand=read("AGENT-HANDOVER.md");if(!agents.includes("establish role before access")||!agents.includes("do not browse or clone this research repository")||!hand.includes("Role-gated entry")||!hand.includes("must **not** browse or clone"))errors.push("role-gated entry");
const fixtures=[
 ["fake reviewer",(m,f,d)=>d.role.reviewer="self"],["false approval",(m,f,d)=>d.admission.approved=true],["physical authorization",(m,f)=>f.physical_operation_authorized=true],["export claimed",(m,f,d,c)=>c.approved_export=true],["decision omission",(m,f,d)=>d.decisions.pop()],["duplicate decision",(m,f,d)=>d.decisions[1]=clone(d.decisions[0])],["decision accepted",(m,f,d)=>d.decisions[0].disposition="ACCEPT"],["analyst source added",(m,f)=>f.pinned_candidates.push(clone(f.reviewer_only[1]))],["review-only promoted",(m,f)=>f.reviewer_only[0].access="REVIEW_CANDIDATE_NOT_ADMITTED"],["wrong profile",(m,f,d,c)=>c.profiles.target_mock.hardware_outputs=true],["widen actuator consumer",(m,f,d,c)=>c.bindings.find(x=>x.id==="raw_actuator").consumers.push("thm_app")],["change module dependency",(m,f,d,c)=>c.modules[0].public_dependencies.push("thm_app")],["fabricated test",(m,f,d,c)=>c.verification_objectives[0].state="PASS"],["unqualified SDK claim",(m,f)=>f.sdk_disposition.status="PRODUCT_ACCEPTED"],["skip WF02",(m)=>m.next.stage="WF-04"],["source pointer introduced",(m,f,d,c)=>c.reference="research/CONSOLIDATED-RESEARCH.md"],["candidate identity changed",(m,f)=>f.derived_candidate="research/CONSOLIDATED-RESEARCH.md"],["review receipt fabricated",(m,f,d)=>d.admission.review_receipt="self-approved"],["SDK evidence omitted",(m,f)=>f.sdk_disposition.evidence=[]],["SDK evidence replaced",(m,f)=>f.sdk_disposition.evidence[2].path="README.md"],["raw ELF identity falsely promoted",(m,f)=>f.sdk_disposition.findings.raw_link_identity_verified=true],["product link falsely promoted",(m)=>m.wf03.product_link_accepted=true]];
const negative_cases=fixtures.map(([name,mut])=>{const a=clone(m),b=clone(f),q=clone(d),z=clone(c);mut(a,b,q,z);return {name,rejected:check(a,b,q,z).length>0};});const safetyFixtures=[
 ["missing safety trace",x=>x.rows.pop()],["wrong primary task",x=>x.rows[1].task_id="THM-WP-SAF-03"],["missing electrical fault requirement",x=>x.rows[1].primary_requirements=x.rows[1].primary_requirements.filter(y=>y!=="THM-NR-06-04")],["merged sensor fault objective",x=>x.rows[2].scenario_objectives[0].id=x.rows[1].scenario_objectives[0].id],["watchdog objective omitted",x=>x.rows[7].scenario_objectives.shift()],["physical evidence replaced with host",x=>x.rows[12].required_evidence_tiers=["HOST_MOCK"]],["fabricated physical evidence",x=>x.rows[13].physical_evidence="PASS"],["false safety execution",x=>x.rows[0].scenario_objectives[0].status="PASS"]];
for(const [name,mut] of safetyFixtures){const x=clone(st);mut(x);negative_cases.push({name,rejected:checkSafety(x,f).length>0});}
if(negative_cases.some(x=>!x.rejected))errors.push("fixture accepted");
const result={passed:errors.length===0,errors,negative_cases,review_rows:d.decisions.length,safety_rows:st.rows.length,safety_scenario_objectives:st.rows.reduce((n,x)=>n+x.scenario_objectives.length,0),prior_blobs_verified:wf.candidate_files.length,hash_records:pinned,scope:"Review packet integrity only; no independent reviewer, approval, export or physical operation."};console.log("THERMION_WF02_PREP "+JSON.stringify(result));if(!result.passed)process.exitCode=1;
