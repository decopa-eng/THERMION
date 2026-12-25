#!/usr/bin/env node
"use strict";
// Original plan consistency policy, not a receipt approval engine.
function reviewPolicy(m,issueIds){
 const errors=[],err=x=>errors.push(x),same=(a,b)=>Array.isArray(a)&&a.every(x=>typeof x==="string")&&new Set(a).size===a.length&&JSON.stringify([...a].sort())===JSON.stringify([...b].sort());
 if(!m||!["02","03","04"].includes(m.revision)||!m.policy||!Array.isArray(m.phases))return {errors:["revision schema"]};
 const p=m.policy;
 if(!same([...p.required_release_gates||[],...p.other_issue_dispositions||[]],issueIds)||!same(p.other_issue_dispositions,["THM-OPEN-006","THM-OPEN-007","THM-OPEN-008","THM-OPEN-009","THM-OPEN-011"]))err("incomplete issue dispositions");
 for(const k of ["final_review_all_task_ids","prohibit_gate_self_attestation","physical_execution_requires_separate_qualified_scope","workflow_status_does_not_authorize_operations","release_exact_accepted_artifact"])if(p[k]!==true)err("missing policy "+k);
 if(!same(p.early_offline_optimization,["WF-04","WF-13","WF-15","WF-17"]))err("early measurement policy");
 if(!same(p.receipt_invalidation_fields,["source_commit","artifact_sha256","toolchain_lock","feature_manifest","board_revision","configuration_generation","measurement_context","applicable_contract_revision"]))err("invalidation identity");
 const by=new Map(m.phases.map(x=>[x.id,x]));const groups={ "WF-02":["THM-WP-CR-04","THM-WP-CR-08"],"WF-15":["THM-WP-SDK-01","THM-WP-REL-01","THM-WP-FWO-01","THM-WP-FWO-02","THM-WP-FWO-03"],"WF-17":["THM-WP-P0-01","THM-WP-P0-03","THM-WP-P0-04","THM-WP-P0-05"],"WF-18":["THM-WP-P0-02","THM-WP-PID-10","THM-WP-FAN-10"],"WF-20":["THM-WP-REL-07","THM-WP-REL-08","THM-WP-REL-09","THM-WP-REL-10","THM-WP-REL-11","THM-WP-REL-12","THM-WP-REL-13"],"WF-21":["THM-WP-REL-15"],"WF-22":["THM-WP-REL-14"]};
 for(const [stage,items] of Object.entries(groups))if(items.some(t=>!by.get(stage)?.tasks?.includes(t)))err("critical task owner "+stage);
 const expectedLanes=["governance","analyst","review","research","implementation","physical_evidence","implementation","implementation","implementation","implementation","implementation","implementation","implementation","implementation","implementation","integration","physical_review","physical_evidence","physical_evidence","optimization","release_preparation","acceptance","release","conditional"];
 for(let i=0;i<expectedLanes.length;i++)if(by.get("WF-"+String(i).padStart(2,"0"))?.lane!==expectedLanes[i])err("stage lane "+i);
 return {errors:[...new Set(errors)],stats:{all_issue_ids:issueIds.length,mandatory_release_gate_ids:p.required_release_gates?.length,other_issue_dispositions:p.other_issue_dispositions?.length,identity_fields:p.receipt_invalidation_fields?.length,early_optimization_stages:p.early_offline_optimization?.length}};
}
function testPolicy(m,issues){
 const clone=x=>JSON.parse(JSON.stringify(x)),stage=(x,id)=>x.phases.find(y=>y.id==="WF-"+id);
 const moves=(x,a,b,id)=>{stage(x,a).tasks=stage(x,a).tasks.filter(t=>t!==id);stage(x,b).tasks.push(id);};
 const tests=[
 ["omit P1/P2 issue",x=>x.policy.other_issue_dispositions.pop()],
 ["duplicate issue",x=>x.policy.other_issue_dispositions.push("THM-OPEN-001")],
 ["skip all-task final review",x=>x.policy.final_review_all_task_ids=false],
 ["self-attest independent gate",x=>x.policy.prohibit_gate_self_attestation=false],
 ["use workflow as hardware authorization",x=>x.policy.workflow_status_does_not_authorize_operations=false],
 ["physical scope waiver",x=>x.policy.physical_execution_requires_separate_qualified_scope=false],
 ["ignore early optimization",x=>x.policy.early_offline_optimization=["WF-19"]],
 ["ignore artifact change",x=>x.policy.receipt_invalidation_fields=x.policy.receipt_invalidation_fields.filter(y=>y!=="artifact_sha256")],
 ["ignore board change",x=>x.policy.receipt_invalidation_fields=x.policy.receipt_invalidation_fields.filter(y=>y!=="board_revision")],
 ["move independent admission into implementation",x=>moves(x,"02","04","THM-WP-CR-08")],
 ["move physical gate before preflight",x=>moves(x,"17","05","THM-WP-P0-04")],
 ["move package hash after final review",x=>moves(x,"20","22","THM-WP-REL-10")],
 ["move qualified gain validation to mock",x=>moves(x,"18","08","THM-WP-PID-10")],
 ["label product source as research",x=>stage(x,"08").lane="research"],
 ["label release as governance",x=>stage(x,"22").lane="governance"]
 ];
 const baseline=reviewPolicy(m,issues);const negative_cases=tests.map(([name,mut])=>{const x=clone(m);mut(x);const r=reviewPolicy(x,issues);return {name,rejected:r.errors.length>0,errors:r.errors.slice(0,3)};});return {baseline,negative_cases,passed:baseline.errors.length===0&&negative_cases.every(x=>x.rejected)};
}
if(require.main===module){const fs=require("node:fs"),path=require("node:path"),root=path.join(__dirname,"..");const m=JSON.parse(fs.readFileSync(path.join(root,"DEVELOPMENT-WORKFLOW.json"),"utf8"));const issues=[...fs.readFileSync(path.join(root,"research","open-issues.md"),"utf8").matchAll(/^\| (THM-OPEN-\d{3}) \|/gm)].map(x=>x[1]);const r=testPolicy(m,issues);console.log(JSON.stringify(r,null,2));if(!r.passed)process.exitCode=1;}
module.exports={reviewPolicy,testPolicy};
