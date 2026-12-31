#!/usr/bin/env node
"use strict";
const fs=require("node:fs"),path=require("node:path"),crypto=require("node:crypto"),cp=require("node:child_process");
const root=path.join(__dirname,".."),read=p=>fs.readFileSync(path.join(root,p),"utf8"),json=p=>JSON.parse(read(p)),exists=p=>fs.existsSync(path.join(root,p)),uniq=a=>new Set(a).size===a.length;
function validate(m,data){
 const errors=[],eq=(a,b,name)=>{if(a!==b)errors.push(name+": "+JSON.stringify(a)+" != "+JSON.stringify(b));};
 const c=m.counts,w=data.w,graph=data.graph,ports=data.ports,app=data.app,a=data.archReceipt.final_verification,r=data.workflowReceipt.final_verification;
 eq(m.status,"DEVELOPMENT_ACTIVE","status");eq(m.workflow_revision,w.revision,"workflow revision");eq(m.architecture_revision,w.architecture_revision,"architecture/workflow");eq(m.architecture_revision,a.architecture_revision,"architecture receipt");
 for(const [key,actual] of Object.entries({tasks:data.tasks.length,packages:data.packages,modules:graph.modules.length,runtime_records:ports.bindings.length,stages:w.phases.length,dependency_edges:w.phases.reduce((n,p)=>n+p.requires.length,0),acceptance_domains:data.cross.acceptance.length,safety_requirements:data.safety.length,physical_gates_open:data.p0.length,open_issue_ids:data.issues.length,source_packages:app.source_packages.length,product_tasks_closed:data.checked,optimization_evidence_total:data.optimizationRows.length,optimization_evidence_completed:data.optimizationRows.filter(x=>/COMPLETE/.test(x)).length}))eq(c[key],actual,key);
 eq(data.tasks.length,342,"stable backlog");eq(uniq(data.tasks),true,"unique backlog");eq(data.checked,0,"product checkbox");eq(w.task_count,c.tasks,"workflow task count");eq(app.task_count,c.tasks,"application count");eq(c.optimization_evidence_total-c.optimization_evidence_completed,data.cross.optimization.length,"open optimization receipts");
 for(const [actual,expect,name] of [[m.master_revision,data.revisions.master,"master revision"],[m.backlog_revision,data.revisions.backlog,"backlog revision"],[m.evidence_contract_revision,data.revisions.evidence,"evidence revision"],[m.task_application_revision,data.revisions.application,"application revision"],[m.content_index_revision,data.revisions.index,"index revision"],[m.architecture_revision,data.revisions.architecture,"architecture document"],[m.workflow_revision,data.revisions.workflow,"workflow document"]])eq(actual,expect,name);
 for(const [v,x,fields] of [[m.architecture_verification,a,{tested_commit:"tested_commit",run_id:"run_id",suites:"passed_markers",negative_cases:"rejected_mutation_markers",valid_projections:"accepted_selection_markers"}],[m.workflow_verification,r,{tested_commit:"tested_commit",run_id:"run_id",suites:"passing_suites",negative_cases:"rejected_negative_cases"}]]){for(const [k,f] of Object.entries(fields))eq(v[k],x[f],k+" receipt");eq(x.conclusion,"success","receipt conclusion");eq(x.checkout_verified,true,"checkout proof");}
 eq(m.workflow_verification.route_assertions,Object.values(r.fixture).filter(Boolean).length,"route assertions");
 for(const [k,f] of Object.entries({reports:"reports",supporting_files:"artifacts",navigation_files:"excluded_navigation",tracked_files:"tracked_research_files"}))eq(m.research_snapshot[k],r.summary[f],"snapshot "+k);
 eq(m.research_snapshot.tested_commit,r.tested_commit,"snapshot commit");eq(m.research_snapshot.unconfirmed_topic_routes,data.exceptions.unconfirmed_topic_routes.length,"uncertain routes");eq(m.research_snapshot.weak_supporting_links,data.exceptions.weak_supporting_links.length,"weak links");eq(data.exceptions.tested_commit,r.tested_commit,"exception snapshot");
 const review=m.wf02?.targeted_source_review,manifest=data.reviewManifest.targeted_source_review,t=data.sourceReview;
 if(!review||!manifest||!t)errors.push("missing live classification");
 else{
  eq(JSON.stringify(review),JSON.stringify(manifest),"live review manifest");
  eq(m.wf02.packet_revision,data.reviewManifest.revision,"live review revision");
  eq(review.reviewed_topic_count,t.rows.length,"classified topic count");
  eq(review.supporting_links_reviewed,t.supporting_links.length,"classified support count");
  eq(review.remaining_topic_routes,data.exceptions.unconfirmed_topic_routes.length-t.rows.length,"remaining topic classification");
  eq(review.weak_artifact_links_unreviewed,data.exceptions.weak_supporting_links.length-t.supporting_links.length,"remaining support classification");
  eq(review.scope,"ANALYST_CLASSIFICATION_COMPLETE_INDEPENDENT_DISPOSITION_PENDING","classification scope");
  eq(t.independent_review,false,"trace independent disposition");
  eq(t.product_implementation_admitted,false,"trace product admission");
  eq(t.physical_operation_authorized,false,"trace physical authority");
  const marker="Current analyst classification: "+t.rows.length+"/"+data.exceptions.unconfirmed_topic_routes.length+" historical topic routes and "+t.supporting_links.length+"/"+data.exceptions.weak_supporting_links.length+" historical supporting links; independent disposition pending.";
  for(const p of data.navigationDocs)if(!read(p).includes(marker))errors.push("stale current classification navigation "+p);
 }
 for(const k of ["independent_review","product_implementation_admitted","physical_operation_authorized","exclusive_agent"])eq(m.authority[k],false,k);
 eq(m.historical_next?.stage,"WF-04","historical starting stage");eq(m.development_role_policy?.id==="THM-POL-001"&&m.development_role_policy?.scope==="HOST_MOCK_FOUNDATION_ONLY"&&m.authority.original_development_authorized===true&&m.wf02?.active_lane_disposition==="OWNER_AUTHORIZED_ROLE_SWITCHING_STAFFING_GATE_SUPERSEDED",true,"live development authority");eq(w.policy.clean_room_gate,"WF-02","admission gate");eq(w.policy.no_exclusive_agent,true,"agent policy");eq(m.checkers.architecture.length,5,"architecture checkers");eq(m.checkers.workflow.length,4,"workflow checkers");eq(uniq([...m.checkers.architecture,...m.checkers.workflow,m.checkers.documentation]),true,"checker uniqueness");
 for(const p of [...Object.values(m.canonical),...m.historical_receipts,...m.checkers.architecture,...m.checkers.workflow,m.checkers.documentation,...(m.checkers.neutral?[m.checkers.neutral]:[]),...(m.checkers.review_preparation?[m.checkers.review_preparation]:[]),m.architecture_verification.receipt,m.workflow_verification.receipt])if(!data.files.has(p))errors.push("missing canonical path "+p);
 errors.push(...require("./check_current_execution.cjs").validateCurrentExecution(m,data.files,json,w.phases.map(p=>p.id)));
 return errors;
}
const match=(s,re)=>[...s.matchAll(re)].map(x=>x[1]);
const rev=p=>read(p).match(/^Revision (\d+(?:\.\d+)?)\s*\|/m)?.[1];
const m=json("CURRENT-PROJECT.json"),w=json("DEVELOPMENT-WORKFLOW.json"),graph=json("spec/MODULE-GRAPH.json"),ports=json("spec/MODULE-PORTS.json"),app=json("spec/RESEARCH-APPLICATION.json"),cross=json("spec/MODULAR-RESEARCH-CROSSWALK.json"),backlog=read("DEVELOPMENT-BACKLOG.md"),issues=read("research/open-issues.md"),opt=read("research/agent98/OPTIMIZATION-PROGRESS.md");
const files=new Set(cp.execFileSync("git",["ls-files","-z"],{cwd:root}).toString().split("\0").filter(Boolean));
const data={w,graph,ports,app,cross,files,reviewManifest:json("spec/review/MANIFEST.json"),sourceReview:json("spec/review/TARGETED-SOURCE-REVIEW.json"),navigationDocs:["README.md","AGENTS.md","AGENT-HANDOVER.md","DEVELOPMENT-WORKFLOW.md","spec/RESEARCH-CONTENT-INDEX.md","PROJECT-STATE.md","DOCUMENTATION-REVIEW.md"],archReceipt:json(m.architecture_verification.receipt),workflowReceipt:json(m.workflow_verification.receipt),exceptions:json("spec/research-index/EXCEPTIONS.json"),tasks:match(backlog,/^- \[[ xX]\] (THM-WP-[A-Z0-9]+-\d{2}) — /gm),checked:match(backlog,/^- \[[xX]\] (THM-WP-[A-Z0-9]+-\d{2}) — /gm).length,packages:match(backlog,/^## (\d+)\. /gm).length,safety:match(read("spec/requirements.md"),/^\| (THM-SAF-\d{3}) \|/gm),issues:match(issues,/^\| (THM-OPEN-\d{3}) \|/gm),p0:match(issues,/^\| (THM-OPEN-\d{3}) \| P0 \|/gm),optimizationRows:opt.split("\n").filter(x=>/^\| (FW|RAM|CPU|WIFI)-0[1-4] \|/.test(x)),revisions:{master:read("research/CONSOLIDATED-RESEARCH.md").match(/\*\*Revision:\*\* (\d+)/)?.[1],backlog:rev("DEVELOPMENT-BACKLOG.md"),evidence:rev("WORKFLOW-EVIDENCE.md"),application:rev("spec/RESEARCH-APPLICATION.md"),index:rev("spec/RESEARCH-CONTENT-INDEX.md"),architecture:rev("spec/MODULAR-ARCHITECTURE.md"),workflow:rev("DEVELOPMENT-WORKFLOW.md")}};
const errors=validate(m,data);
const mutations=[["stale master",x=>x.master_revision="08"],["stale workflow",x=>x.workflow_revision="02"],["task inflation",x=>x.counts.tasks++],["missing P0",x=>x.counts.physical_gates_open--],["invented product closure",x=>x.counts.product_tasks_closed++],["wrong receipt",x=>x.workflow_verification.tested_commit="unknown"],["source drift promotion",x=>x.research_snapshot.tested_commit="main"],["false independence",x=>x.authority.independent_review=true],["physical permission",x=>x.authority.physical_operation_authorized=true],["exclusive ownership",x=>x.authority.exclusive_agent=true],["wrong next stage",x=>x.next.stage="WF-21"],["stale integration revision",x=>x.active_software_first.revision=360],["stale candidate",x=>x.active_software_first.current_execution.candidate_revision--],["stale verified revision",x=>x.active_software_first.current_execution.latest_verified_revision--],["wrong candidate commit",x=>x.active_software_first.current_execution.candidate_commit="0".repeat(40)],["wrong verified receipt",x=>x.active_software_first.current_execution.latest_verified_receipt="spec/review/CANDIDATE-API-TARGET-REV345-VERIFIED.json"],["wrong candidate input",x=>x.active_software_first.current_execution.candidate_input_commit="0".repeat(40)],["invented native count",x=>x.active_software_first.current_execution.verified_ci.native_checks_per_profile++],["historical stage presented as live",x=>x.next.stage="WF-04"],["wrong historical stage",x=>x.historical_next.stage="WF-15"],["C scoped closure lost",x=>x.active_software_first.current_execution.int_344.C.software_status="OPEN"],["C local evidence omitted",x=>delete x.active_software_first.current_execution.int_344.C.local_transport],["C external falsely completed",x=>x.active_software_first.current_execution.int_344.C.external_transport.software_status="VERIFIED_SCOPED"],["C field falsely completed",x=>x.active_software_first.current_execution.int_344.C.field_acceptance.status="PASS"],["C physical authorization",x=>x.active_software_first.current_execution.int_344.C.physical_operation_authorized=true],["missing owner role authorization",x=>x.authority.original_development_authorized=false],["missing checker",x=>x.checkers.workflow.pop()],["broken canonical link",x=>x.canonical.workflow="missing.md"],["stale live review revision",x=>x.wf02.packet_revision="07"],["stale classified topic count",x=>x.wf02.targeted_source_review.reviewed_topic_count=20],["stale supporting-link count",x=>x.wf02.targeted_source_review.weak_artifact_links_unreviewed=15],["classification promoted to acceptance",x=>x.wf02.targeted_source_review.scope="INDEPENDENT_ACCEPTANCE"]];
const rejected=mutations.map(([name,mut])=>{const x=JSON.parse(JSON.stringify(m));mut(x);return {name,rejected:validate(x,data).length>0};});if(rejected.some(x=>!x.rejected))errors.push("negative fixture accepted");
const linksDocs=["README.md","AGENTS.md","AGENT-HANDOVER.md","PROJECT-STATE.md","DEVELOPMENT-BACKLOG.md","WORKFLOW-EVIDENCE.md","DEVELOPMENT-WORKFLOW.md","spec/requirements.md","spec/MODULAR-ARCHITECTURE.md","spec/MODULAR-SELECTION.md","spec/MODULAR-RESEARCH-CROSSWALK.md","spec/MODULE-PORTS.md","spec/RESEARCH-APPLICATION.md","spec/RESEARCH-CONTENT-INDEX.md","DOCUMENTATION-REVIEW.md"];
let linkCount=0;for(const p of linksDocs){for(const hit of read(p).matchAll(/\]\(([^)\n]+)\)/g)){let target=hit[1].trim().split("#")[0];if(!target||/^[a-z]+:/i.test(target))continue;const resolved=path.posix.normalize(path.posix.join(path.posix.dirname(p),target));linkCount++;if(!exists(resolved))errors.push("broken local link "+p+" -> "+target);}}
const indexed=[],reportReceipt=data.workflowReceipt;for(const shard of reportReceipt.index_shards){const q=json(shard.path);if(q.tested_commit!==m.research_snapshot.tested_commit||q.records.length!==shard.records)errors.push("index shard identity "+shard.path);if(shard.kind==="reports"||shard.kind==="artifacts")indexed.push(...q.records.map(x=>({path:x[0],sha:x[1],bytes:x[2]})));}const deltas=new Map(m.research_snapshot.editorial_deltas.map(x=>[x.path,x.current_blob]));const drift=[],seen=new Set();for(const x of indexed){if(seen.has(x.path)||!files.has(x.path)){errors.push("index path "+x.path);continue;}seen.add(x.path);const b=fs.readFileSync(path.join(root,x.path)),sha=crypto.createHash("sha256").update(b).digest("hex");if(sha!==x.sha||b.length!==x.bytes){drift.push(x.path);const blob=crypto.createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex");if(deltas.get(x.path)!==blob)errors.push("unrecorded research source drift "+x.path);}}
if(indexed.length!==m.research_snapshot.reports+m.research_snapshot.supporting_files||drift.length!==deltas.size||drift.some(x=>!deltas.has(x)))errors.push("snapshot inventory mismatch");
// Keep the historical inventory immutable. Explicit new research paths are
// live, unadmitted supplements; their contents are not validated by this audit.
// Require exact set equality, not just a matching count.
const {partition}=require("./check_research_inventory.cjs");
const liveResearchErrors=(snapshot,paths,indexedPaths)=>partition(snapshot,paths,indexedPaths).errors;
errors.push(...liveResearchErrors(m.research_snapshot,files,seen));
const supplementNegatives=[
 ["unlisted new research",m.research_snapshot,new Set([...files,"research/unlisted.md"])],
 ["removed historical navigation",m.research_snapshot,new Set([...files].filter(x=>x!=="research/RESEARCH-TO-WORKFLOW.md"))],
 ["duplicate indexed research",{...m.research_snapshot,post_snapshot_additions:[{path:indexed[0].path,first_commit:m.research_snapshot.tested_commit,scope:"UNADMITTED_POST_SNAPSHOT_SUPPLEMENT"}]},files],
 ["promoted supplement",{...m.research_snapshot,post_snapshot_additions:[{path:"research/agent03/CONSOLIDATED-RESEARCH.md",first_commit:m.research_snapshot.tested_commit,scope:"PRODUCT_ACCEPTANCE"}]},files],
 ["missing supplement",{...m.research_snapshot,post_snapshot_additions:[]},files]
];
for(const [name,snapshot,paths] of supplementNegatives){
 const bad=liveResearchErrors(snapshot,paths,seen).length>0;
 rejected.push({name,rejected:bad});if(!bad)errors.push("research supplement negative accepted: "+name);
}

// Regression for the next atomic source/receipt/index commit, which
// cannot know its own SHA before creation. No real new task or receipt.
const {validateCurrentExecution}=require("./check_current_execution.cjs");
const future=JSON.parse(JSON.stringify(m)),fo=future.active_software_first,fe=fo.current_execution;
const fp="spec/review/CANDIDATE-FUTURE-FIXTURE-REV"+(fe.candidate_revision+1)+".json";
fe.candidate_revision++;fo.revision=fe.candidate_revision;fe.candidate_receipt=fp;
fe.candidate_status="PENDING_EXACT_CI";fe.candidate_commit=null;fe.candidate_input_commit=fe.latest_verified_commit;
const ff=new Set([...files,fp]),fc={revision:fe.candidate_revision,input_commit:fe.candidate_input_commit,previous_verified:fe.latest_verified_receipt,physical_operation_authorized:false,product_acceptance:false,independent_acceptance:false};
const fl=p=>p===fp?fc:json(p),phaseIds=w.phases.map(x=>x.id);
const pendingErrors=validateCurrentExecution(future,ff,fl,phaseIds);
if(pendingErrors.length)errors.push("valid atomic pending index rejected: "+pendingErrors.join("; "));
for(const [name,mut] of [
 ["pending promoted without verified receipt",x=>x.candidate_status="VERIFIED_SCOPED"],
 ["pending parent mismatch",x=>x.candidate_input_commit="1".repeat(40)],
 ["pending candidate forged zero identity",x=>x.candidate_commit="0".repeat(40)]
]){
 const x=JSON.parse(JSON.stringify(future));mut(x.active_software_first.current_execution);
 const bad=validateCurrentExecution(x,ff,fl,phaseIds).length>0;
 rejected.push({name,rejected:bad});if(!bad)errors.push("pending negative accepted: "+name);
}
// Validate retained SDK evidence without pretending that a new SDK run
// occurred. Only applicable when the live verified receipt carries it.
const liveReceipt=m.active_software_first.current_execution.latest_verified_receipt;
const liveEvidence=json(liveReceipt);
if(liveEvidence.linux_runtime?.reused_from){
 const carriedNegatives=[
  ["carried SDK commit drift",x=>x.reused_from.commit="1".repeat(40)],
  ["carried SDK changed runtime source",x=>x.reused_from.changed_paths.push("firmware/candidate_signed_exchange/main/candidate_application.cpp")]
 ];
 if(liveEvidence.linux_runtime.reused_from.resource_sampler_exclusion){
  carriedNegatives.push(
   ["carried sampler manifest drift",x=>x.reused_from.resource_sampler_exclusion.manifest_after="1".repeat(40)],
   ["carried sampler workflow drift",x=>x.reused_from.resource_sampler_exclusion.workflow_after="1".repeat(40)],
   ["carried sampler source included",x=>x.reused_from.resource_sampler_exclusion.sampler_and_fake_tests_absent=false]);
 }
 for(const [name,mut] of carriedNegatives){
  const badReceipt=JSON.parse(JSON.stringify(liveEvidence));mut(badReceipt.linux_runtime);
  const bad=validateCurrentExecution(m,files,p=>p===liveReceipt?badReceipt:json(p),phaseIds).length>0;
  rejected.push({name,rejected:bad});if(!bad)errors.push("retained SDK negative accepted: "+name);
 }
}
const result={passed:errors.length===0,errors,positive_pending_fixture_passed:pendingErrors.length===0,negative_cases:rejected,document_link_count:linkCount,documents_checked:linksDocs.length,pinned_records:indexed.length,unchanged_records:indexed.length-drift.length,recorded_editorial_deltas:drift,scope:"Documentation consistency only; not product or independent evidence."};console.log("THERMION_DOC_RESULT "+JSON.stringify(result));if(!result.passed)process.exitCode=1;
