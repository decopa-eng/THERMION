#!/usr/bin/env node
"use strict";
// Bounded technical ledger consistency; neither CI authenticity nor product acceptance.
const fs=require("node:fs"),path=require("node:path"),crypto=require("node:crypto");
const root=path.join(__dirname,"..");
// Historical software closure evidence belongs to the exact tested Git
// revision, not the evolving working tree. Preserve current receipt/schema
// validation and all negative mutation checks; missing Git history fails.
const {execFileSync}=require("node:child_process");
const historicalTrees=new Map();
function historicalBlob(commit,p){
 if(!/^[0-9a-f]{40}$/.test(commit))throw Error("Invalid historical commit");
 let tree=historicalTrees.get(commit);
 if(!tree){
  tree=new Map();
  const raw=execFileSync("git",["ls-tree","-rz","--full-tree",commit],{cwd:root,encoding:"utf8",maxBuffer:16*1024*1024});
  for(const entry of raw.split("\0")){
   if(!entry)continue;
   const tab=entry.indexOf("\t"),fields=entry.slice(0,tab).split(" ");
   if(tab<0||fields.length!==3)throw Error("Malformed historical tree "+commit);
   if(fields[1]==="blob")tree.set(entry.slice(tab+1),fields[2]);
  }
  historicalTrees.set(commit,tree);
 }
 const sha=tree.get(p);
 if(!sha)throw Error("Missing historical blob "+commit+":"+p);
 return sha;
}
const read=p=>{const b=fs.readFileSync(path.join(root,p));return {content:b.toString("utf8"),sha:crypto.createHash("sha1").update(Buffer.from("blob "+b.length+"\0")).update(b).digest("hex")};};
const j=p=>JSON.parse(read(p).content);
function validate(d,a,b,c,source){
 const req=(ok,msg)=>{if(!ok)throw Error(msg)},eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y),key=x=>x.type+":"+x.id;
 req(d.decisions.length===249&&new Set(d.decisions.map(key)).size===249&&d.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW"&&x.evidence===null),"formal inventory drift");
 req(eq(a.rows.map(key),d.decisions.map(key)),"249 row identities/order");
 req(a.rows.every(x=>x.independent_acceptance===false&&x.product_acceptance===false),"historical acceptance promotion");
 const old=a.rows.filter(x=>x.type==="REQUIREMENT"),direct=old.filter(x=>x.evidence?.some(e=>e.tier==="HOST_TEST_SOURCE_AND_SUCCESSFUL_SUITE"));
 req(old.length===89&&direct.length===52,"initial counts");
 req(eq(b.rows.map(x=>x.id),old.filter(x=>!direct.includes(x)).map(x=>x.id)),"Rev266 gap coverage");
 req(eq(c.rows.map(x=>x.id),b.rows.filter(x=>!x.assertion).map(x=>x.id)),"Rev267 gap coverage");
 req([b,c].every(z=>z.product_acceptance===false&&z.physical_operation_authorized===false&&z.rows.every(x=>x.product_acceptance===false&&x.independent_acceptance===false&&x.whole_objective_executed===false)),"acceptance promotion");
 const suites={host:{commit:"6d95e43e995407f50fc2faca756fb119d21f2c63",run:51995024707,jobs:[160761767431,160761767761]},printer:{commit:"5cd84c512d36cb19b1caf4f9ae224ecf81611056",run:51855231954,jobs:[160317199594,160317200017]},update:{commit:"869e85cc7b74f6352cf9c625e1c4ac106981d388",run:51846793536,jobs:[160290091934,160290092181]},static:{commit:"36166e602321c7a541d5f11d0d7618eee3e2b254",run:51998642817,jobs:[160773383161]}};
 const kind=p=>p.startsWith("firmware/printer_mock/tests/")?"printer":p.startsWith("firmware/update_mock/tests/")?"update":p.startsWith("firmware/host/tests/")||p.startsWith("firmware/network_mock/tests/")||p.startsWith("firmware/web_ui/tests/")?"host":["tools/test_optimization_intake.cjs","tools/check_product_scope_dossier.cjs"].includes(p)?"static":null;
 function anchor(e,range,read){
  const k=kind(e.path);req(k!==null,"unexpected test path "+e.path);const s=suites[k];
  req(e.tested_commit===s.commit&&e.run_id===s.run&&eq(e.job_ids,s.jobs),"wrong CI suite "+e.path);
  if(!read)return;
  // The dossier checker legitimately evolved with the owner directive.
  // Its historical static assertion still binds to the exact old test
  // commit and source lines, not the current checker implementation.
  const f=e.path==="tools/check_product_scope_dossier.cjs"?
    {sha:historicalBlob(s.commit,e.path),content:execFileSync("git",["show",s.commit+":"+e.path],{cwd:root,encoding:"utf8"})}:source(e.path);
  req(f.sha===e.blob_sha,"source blob drift "+e.path);
  const lines=f.content.split("\n");
  if(range)req(Number.isInteger(e.line_start)&&Number.isInteger(e.line_end)&&e.line_start>0&&e.line_end>=e.line_start&&e.line_end<=lines.length&&eq(e.source_lines,lines.slice(e.line_start-1,e.line_end)),"line range drift "+e.path);
  else req(Number.isInteger(e.line)&&e.line>0&&e.line<=lines.length,"line out of bounds");
 }
 const corrections=b.corrected_prior_suite_links;req(corrections.length===5&&new Set(corrections.map(x=>x.id)).size===5,"correction inventory");
 const used=new Set();
 for(const x of direct)for(const e of x.evidence.filter(e=>e.tier==="HOST_TEST_SOURCE_AND_SUCCESSFUL_SUITE")){
  const k=kind(e.path);if(k==="printer"||k==="update"){const q=corrections.find(y=>y.id===x.id);req(q&&q.path===e.path&&q.line===e.line&&q.blob_sha===e.blob_sha&&q.previous_run_id===e.run_id,"missing exact CI correction "+x.id);anchor(q,false,true);used.add(x.id);}else anchor(e,false,false);
 }
 req(used.size===5,"unused correction");
 for(const z of [b,c])for(const x of z.rows){if(x.assertion){req(x.assertion.tier==="BOUNDED_PARTIAL_ASSERTION_NOT_WHOLE_OBJECTIVE"&&kind(x.assertion.path)!=="static","wrong assertion tier");anchor(x.assertion,true,true);}if(x.static_check){req(x.static_check.tier==="STATIC_SYNTHETIC_CHECK_NOT_FIRMWARE_ASSERTION"&&kind(x.static_check.path)==="static","wrong static tier");anchor(x.static_check,true,true);}}
 const nb=b.rows.filter(x=>x.assertion).length,nc=c.rows.filter(x=>x.assertion).length,ns=c.rows.filter(x=>x.static_check).length,total=52+nb+nc;
 req(nb===5&&nc===1&&ns===4&&c.counts.total_partial_assertion_anchored===total&&c.counts.remaining_without_direct_assertion===89-total&&c.counts.formal_independent_pending===249&&c.counts.product_tasks_closed===0,"derived counts");
 return {inventory:249,partial_assertions:total,remaining_direct_assertions:89-total,corrected_ci_links:used.size,static_checks:ns,product_acceptance:false};
}
function selftest(d,a,b,c,source){
 const clone=x=>JSON.parse(JSON.stringify(x)),mutations=[
 x=>x[0].decisions.pop(),x=>x[0].decisions[0].disposition="APPROVED",x=>x[1].rows.reverse(),x=>x[1].rows[0].product_acceptance=true,
 x=>x[2].rows.pop(),x=>x[2].corrected_prior_suite_links[0].run_id=51995024707,x=>x[2].corrected_prior_suite_links[0].job_ids.reverse(),
 x=>x[2].corrected_prior_suite_links[0].line++,x=>x[2].corrected_prior_suite_links.pop(),x=>x[3].rows.pop(),
 x=>x[3].rows[0].independent_acceptance=true,x=>x[3].rows.find(y=>y.assertion).assertion.blob_sha="0".repeat(40),
 x=>x[3].rows.find(y=>y.assertion).assertion.source_lines[0]="forged",x=>x[3].rows.find(y=>y.assertion).assertion.line_end=999999,
 x=>x[3].rows.find(y=>y.assertion).assertion.run_id=51998642817,x=>x[3].rows.find(y=>y.static_check).static_check.tier="BOUNDED_PARTIAL_ASSERTION_NOT_WHOLE_OBJECTIVE",
 x=>x[3].counts.remaining_without_direct_assertion=0,x=>x[3].counts.formal_independent_pending=0];
 const result=validate(d,a,b,c,source);let negative=0;
 for(const m of mutations){const x=clone([d,a,b,c]);m(x);let rejected=false;try{validate(...x,source)}catch{rejected=true}if(!rejected)throw Error("negative fixture accepted "+negative);negative++;}
 return {...result,negative_cases_rejected:negative};
}
const d=j("spec/review/DECISIONS.json"),a=j("spec/review/TECHNICAL-EVIDENCE-REV265.json"),b=j("spec/review/TECHNICAL-EVIDENCE-REV266.json"),c=j("spec/review/TECHNICAL-EVIDENCE-REV267.json");
if(b.previous_ledger.blob_sha!==read("spec/review/TECHNICAL-EVIDENCE-REV265.json").sha||c.previous_ledger.blob_sha!==read("spec/review/TECHNICAL-EVIDENCE-REV266.json").sha)throw Error("historical ledger blob drift");
console.log("THERMION_TECHNICAL_LEDGER "+JSON.stringify(selftest(d,a,b,c,read)));

function validate268(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b),sorted=a=>[...new Set(a)].sort();
 const pins=["spec/MODULE-GRAPH.json","spec/MODULE-PORTS.json","spec/review/TECHNICAL-EVIDENCE-REV265.json","spec/review/TECHNICAL-EVIDENCE-REV267.json","firmware/full_mock/dependency-reference-rev231.json","firmware/host/tests/config_tests.cpp","spec/review/DECISIONS.json","firmware/host/tests/runtime_tests.cpp","firmware/host/tests/local_ui_tests.cpp"];
 req(eq(sorted(Object.keys(v.source_blobs)),sorted(pins)),"Rev268 source inventory");
 for(const p of pins)req(v.source_blobs[p]===read(p).sha,"Rev268 source pin "+p);
 const [g,p,a,c,d]=pins.slice(0,5).map(x=>JSON.parse(read(x).content));
 const own=x=>{const q=x.split("/");return ["host","network_mock","target_mock"].includes(q[0])&&q[1]==="components"?q[2]:null;};
 const units=Object.keys(d.full).sort(),inputs=sorted(Object.values(d.full).flat()),prev=a.rows.filter(x=>x.type==="MODULE"),oldPorts=a.rows.filter(x=>x.type==="PORT");
 req(v.product_acceptance===false&&v.physical_operation_authorized===false&&v.modules.length===33&&v.port_rows.length===62&&v.remaining_requirements.length===31,"Rev268 scope/count");
 req(eq(v.modules.map(x=>x.id),g.modules.map(x=>x.id)),"Rev268 module order");
 for(const [i,x] of v.modules.entries()){
  const m=g.modules[i],pr=prev[i],u=units.filter(y=>own(y)===m.id);
  req(x.id===pr.id&&x.category===pr.category&&eq(x.public_deps,m.public_deps)&&eq(x.private_deps,m.private_deps)&&eq(x.declared_profiles,Object.entries(g.profiles).filter(([,q])=>q.enabled.includes(x.id)).map(([k])=>k)),"Rev268 module declaration "+x.id);
  req(eq(x.recorded_units,u)&&eq(x.recorded_other_inputs,inputs.filter(y=>own(y)===x.id&&!units.includes(y)))&&eq(x.grouped_fixture_units_nonexclusive,pr.fixture_group?units.filter(y=>y.startsWith(pr.fixture_group+"/")):[])&&eq(x.recorded_transitive_owner_inputs,sorted(u.flatMap(y=>d.full[y].map(own).filter(z=>z&&z!==x.id)))),"Rev268 module evidence "+x.id);
  req(x.runtime_lifetime_verified===false&&x.product_acceptance===false&&x.independent_acceptance===false&&x.product_provider_identity===null,"Rev268 module promotion");
 }
 const by=new Map(v.modules.map(x=>[x.id,x]));
 const fixtures={"BIND-01":["firmware/host/tests/runtime_tests.cpp",69,96,"thm_runtime"],"BIND-09":["firmware/host/tests/local_ui_tests.cpp",23,50,"thm_local_ui"],"BIND-10":["firmware/host/tests/local_ui_tests.cpp",45,85,"thm_local_ui"],"BIND-17":["firmware/host/tests/config_tests.cpp",41,80,"thm_config"]};
 function anchor(e,expected){req(e&&e.path===expected[0]&&e.line_start===expected[1]&&e.line_end===expected[2]&&e.blob_sha===read(e.path).sha&&eq(e.source_lines,read(e.path).content.split("\n").slice(e.line_start-1,e.line_end))&&e.tested_commit==="6d95e43e995407f50fc2faca756fb119d21f2c63"&&e.run_id===51995024707&&eq(e.job_ids,[160761767431,160761767761]),"Rev268 anchor identity");if(expected[3])req(e.consumer===expected[3],"Rev268 fixture consumer");}
 for(const [i,x] of v.port_rows.entries()){
  const b=p.bindings[i],pr=oldPorts[i],provider=by.get(b.provider);
  req(x.id===pr.id&&x.port===b.id&&x.provider===b.provider&&eq(x.profiles,b.profiles)&&x.kind===b.kind&&x.contract===b.contract&&eq(x.consumers.map(y=>y.consumer),b.consumers),"Rev268 binding declaration "+x.id);
  const category=b.provider.startsWith("fixture:")?"SYNTHETIC_FIXTURE_ONLY":b.id==="raw_actuator"?"PHYSICAL_BACKEND_EXCLUDED":b.id==="permit"?"DENIAL_ONLY_NO_POSITIVE_PERMIT":!b.profiles.some(y=>y!=="product_candidate")?"PRODUCT_ONLY_DECLARATION":provider.category==="UNAVAILABLE_PROVIDER_MOCK"?"UNAVAILABLE_PROVIDER_WITNESS":"BOUNDED_MOCK_ENDPOINTS";
  req(x.category===category&&x.provider_category===(provider?.category??"FIXTURE_ONLY"),"Rev268 binding category "+x.id);
  for(const y of x.consumers){const owner=by.get(y.consumer);req(y.category===owner.category&&eq(y.consumer_units_with_recorded_provider_input,provider?owner.recorded_units.filter(u=>d.full[u].some(z=>own(z)===b.provider)):[]),"Rev268 recorded input "+x.id);}
  if(fixtures[x.id])anchor(x.partial_fixture_assertion,fixtures[x.id]);else req(!x.partial_fixture_assertion,"Rev268 unreviewed fixture anchor");
  req(x.runtime_binding_verified===false&&x.product_acceptance===false&&x.independent_acceptance===false,"Rev268 port promotion");
 }
 const gaps=c.rows.filter(x=>!x.assertion);
 req(eq(v.remaining_requirements.map(x=>x.id),gaps.map(x=>x.id)),"Rev268 remaining identities");
 for(const [i,x] of v.remaining_requirements.entries()){const q=gaps[i];req(eq(x.required_evidence,q.required_evidence)&&x.next_evidence===q.next_required_evidence&&x.host_assertion_applicable===q.required_evidence.some(y=>y==="host"||y==="host model")&&x.disposition===(x.id==="THM-NR-22-03"?"PARTIAL_HOST_ASSERTION_ANCHORED":"RETAINED_REQUIRED_EVIDENCE_OPEN")&&x.product_acceptance===false&&x.independent_acceptance===false&&x.whole_objective_executed===false,"Rev268 gap scope");}
 req(v.assertion.id==="THM-NR-22-03"&&v.assertion.tier==="BOUNDED_PARTIAL_ASSERTION_NOT_WHOLE_OBJECTIVE","Rev268 assertion tier");anchor(v.assertion,[pins[5],39,51]);
 const expected={original_inventory:249,modules_reviewed:33,bindings_reviewed:62,bindings_with_recorded_direct_consumer_provider_input:v.port_rows.filter(x=>x.consumers.some(y=>y.consumer_units_with_recorded_provider_input.length)).length,requirements_reclassified:31,new_partial_assertion_anchors:1,total_partial_assertion_anchored:59,remaining_without_direct_assertion:30,remaining_with_host_or_host_model_tier:v.remaining_requirements.filter(x=>x.id!==v.assertion.id&&x.host_assertion_applicable).length,formal_independent_pending:249,product_tasks_closed:0,bindings_with_partial_fixture_assertion:4,bindings_without_partial_fixture_assertion:58};
 req(eq(v.counts,expected),"Rev268 derived counts");
 return expected;
}
function selftest268(v,read){
 const out=validate268(v,read);const cases=[x=>x.modules.pop(),x=>x.modules[0].recorded_units.push("invented"),x=>x.modules[1].runtime_lifetime_verified=true,x=>x.modules[4].category="DIRECT_MOCK_UNIT",x=>x.port_rows.reverse(),x=>x.port_rows[13].category="BOUNDED_MOCK_ENDPOINTS",x=>x.port_rows[9].runtime_binding_verified=true,x=>x.port_rows[9].partial_fixture_assertion.consumer="thm_runtime",x=>x.port_rows[9].partial_fixture_assertion.source_lines[0]="forged",x=>x.port_rows[1].partial_fixture_assertion=x.port_rows[9].partial_fixture_assertion,x=>x.remaining_requirements.pop(),x=>x.remaining_requirements[0].host_assertion_applicable=false,x=>x.assertion.run_id=1,x=>x.counts.remaining_without_direct_assertion=0,x=>x.source_blobs["spec/MODULE-GRAPH.json"]="bad",x=>x.product_acceptance=true];
 let negative=0;for(const m of cases){const q=JSON.parse(JSON.stringify(v));m(q);let rejected=false;try{validate268(q,read)}catch{rejected=true}if(!rejected)throw Error("Rev268 negative fixture accepted "+negative);negative++;}
 return {...out,negative_cases_rejected:negative};
}
console.log("THERMION_OWNERSHIP_LEDGER "+JSON.stringify(selftest268(j("spec/review/TECHNICAL-EVIDENCE-REV268.json"),read)));

function validate269(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const paths=["spec/review/TECHNICAL-EVIDENCE-REV268.json","tools/board_resource_model.hpp","tools/test_board_resource_model.cpp",".github/workflows/development-workflow.yml","spec/review/DECISIONS.json"];
 const historicalWorkflow=".github/workflows/development-workflow.yml";
 // Rev269 pinned the workflow that actually ran its host model. The
 // current workflow may evolve (e.g. checkout depth for historical pins).
 // All other current receipt/source validation and negative cases remain.
 req(eq(Object.keys(v.source_blobs),paths),"Rev269 source inventory");
 for(const p of paths)req((p===historicalWorkflow?
  historicalBlob("87c8404cbce537197036afa05b238443a0397d8d",p):read(p).sha)===v.source_blobs[p],"Rev269 pin drift "+p);
 req(v.previous_ledger.path===paths[0]&&v.previous_ledger.blob_sha===read(paths[0]).sha,"Rev269 predecessor");
 const prior=JSON.parse(read(paths[0]).content),formal=JSON.parse(read(paths[4]).content),old=prior.remaining_requirements.filter(x=>x.id!==prior.assertion.id);
 const ids=["THM-NR-01-02","THM-NR-01-03"],ranges=[[[31,37],[45,50],[53,78]],[[38,50],[53,54],[59,60]]],commit="87c8404cbce537197036afa05b238443a0397d8d";
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev269 scope");
 req(eq(v.rows.map(x=>x.id),old.map(x=>x.id))&&eq(v.anchors.map(x=>x.id),ids),"Rev269 identity");
 req(eq(v.model_ci,[{tested_commit:"a28f6a1d30b4910955e813904e04dcea6bf7020e",run_id:52000583405,job_id:160779654808,checks:715,passed:715},{tested_commit:commit,run_id:52000706186,job_id:160780064521,checks:1394,passed:1394}]),"Rev269 historical CI identity");
 const bounded=x=>x.whole_objective_executed===false&&x.product_acceptance===false&&x.independent_acceptance===false;
 for(const [i,x] of v.rows.entries()){const q=old[i];req(bounded(x)&&eq(x.required_evidence,q.required_evidence)&&x.host_assertion_applicable===q.host_assertion_applicable&&x.next_evidence===q.next_evidence&&x.disposition===(ids.includes(x.id)?"PARTIAL_HOST_SYMBOLIC_MODEL_ASSERTION_ANCHORED":"RETAINED_REQUIRED_EVIDENCE_OPEN"),"Rev269 requirement scope");}
 for(const [i,x] of v.anchors.entries()){
  req(bounded(x)&&x.tier==="BOUNDED_PARTIAL_HOST_SYMBOLIC_MODEL_ASSERTION"&&x.path===paths[2]&&x.blob_sha===read(paths[2]).sha&&x.tested_commit===commit&&x.run_id===52000706186&&x.job_id===160780064521&&eq(x.ranges,ranges[i])&&eq(x.source_ranges.map(r=>[r.line_start,r.line_end]),ranges[i]),"Rev269 anchor identity");
  for(const r of x.source_ranges)req(eq(r.source_lines,read(x.path).content.split("\n").slice(r.line_start-1,r.line_end)),"Rev269 source range");
 }
 const counts={original_inventory:249,requirements_reclassified:old.length,new_partial_symbolic_host_assertion_anchors:ids.length,total_partial_assertion_anchored:prior.counts.total_partial_assertion_anchored+ids.length,remaining_without_direct_assertion:old.length-ids.length,remaining_with_host_or_host_model_tier:v.rows.filter(x=>x.host_assertion_applicable&&!ids.includes(x.id)).length,formal_independent_pending:249,product_tasks_closed:0,bindings_without_partial_fixture_assertion:prior.counts.bindings_without_partial_fixture_assertion};
 req(eq(counts,v.counts),"Rev269 derived counts");return counts;
}
function selftest269(v,read){
 const counts=validate269(v,read),cases=[x=>x.rows.pop(),x=>x.rows.reverse(),x=>x.anchors.pop(),x=>x.anchors[0].tier="PRODUCT",x=>x.anchors[1].whole_objective_executed=true,x=>x.anchors[0].source_ranges[0].source_lines[0]="forged",x=>x.model_ci[1].passed=1393,x=>x.model_ci[1].job_id=0,x=>x.counts.remaining_without_direct_assertion=0,x=>x.source_blobs["tools/board_resource_model.hpp"]="bad",x=>x.source_blobs[".github/workflows/development-workflow.yml"]="bad",x=>x.rows[0].independent_acceptance=true,x=>x.physical_operation_authorized=true];
 let rejected=0;for(const mutate of cases){const x=JSON.parse(JSON.stringify(v));mutate(x);let fail=false;try{validate269(x,read)}catch{fail=true}if(!fail)throw Error("Rev269 negative accepted "+rejected);++rejected;}return {...counts,negative_cases_rejected:rejected};
}
console.log("THERMION_BOARD_EVIDENCE_LEDGER "+JSON.stringify(selftest269(j("spec/review/TECHNICAL-EVIDENCE-REV269.json"),read)));

function validate270(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const paths=["spec/review/TECHNICAL-EVIDENCE-REV269.json","tools/offline_plant_model.hpp","tools/test_offline_plant_model.cpp","firmware/host/tests/mode_tests.cpp",".github/workflows/offline-plant-model.yml","spec/review/DECISIONS.json"];
 req(eq(Object.keys(v.source_blobs),paths),"Rev270 source inventory");for(const p of paths)req(read(p).sha===v.source_blobs[p],"Rev270 source pin "+p);
 const prior=JSON.parse(read(paths[0]).content),formal=JSON.parse(read(paths[5]).content),old=prior.rows.filter(x=>x.disposition==="RETAINED_REQUIRED_EVIDENCE_OPEN");
 req(v.previous_ledger.path===paths[0]&&v.previous_ledger.blob_sha===read(paths[0]).sha,"Rev270 predecessor");
 const commit="e2524cb68409d3975e081d86abe8745fbc28ed1d";
 const defs=[["THM-NR-10-01",2,[[14,22],[25,81]],commit,52001523632,[160782653904],"BOUNDED_PARTIAL_HOST_SYMBOLIC_MODEL_ASSERTION"],["THM-NR-24-01",3,[[21,49]],"6d95e43e995407f50fc2faca756fb119d21f2c63",51995024707,[160761767431,160761767761],"BOUNDED_PARTIAL_HOST_ASSERTION"]];
 const ids=defs.map(x=>x[0]);
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev270 scope");
 req(eq(v.rows.map(x=>x.id),old.map(x=>x.id))&&eq(v.anchors.map(x=>x.id),ids),"Rev270 identity");
 req(eq(v.model_ci,[{tested_commit:"4bcbf5d490ea748a0d859707801a7b89da271261",run_id:52001468776,job_id:160782479222,checks:5859,passed:5859},{tested_commit:commit,run_id:52001523632,job_id:160782653904,checks:5867,passed:5867}]),"Rev270 CI identity");
 const bounded=x=>x.whole_objective_executed===false&&x.product_acceptance===false&&x.independent_acceptance===false;
 for(const [i,x] of v.rows.entries()){const q=old[i];req(bounded(x)&&eq(x.required_evidence,q.required_evidence)&&x.host_assertion_applicable===q.host_assertion_applicable&&x.next_evidence===q.next_evidence&&x.disposition===(ids.includes(x.id)?"PARTIAL_HOST_ASSERTION_ANCHORED":"RETAINED_REQUIRED_EVIDENCE_OPEN"),"Rev270 requirement scope");}
 for(const [i,x] of v.anchors.entries()){
  const [id,p,ranges,sha,run,jobs,tier]=defs[i];
  req(bounded(x)&&x.id===id&&x.tier===tier&&x.path===paths[p]&&x.blob_sha===read(paths[p]).sha&&x.tested_commit===sha&&x.run_id===run&&eq(x.job_ids,jobs)&&eq(x.ranges,ranges)&&eq(x.source_ranges.map(r=>[r.line_start,r.line_end]),ranges),"Rev270 anchor identity");
  for(const r of x.source_ranges)req(eq(r.source_lines,read(x.path).content.split("\n").slice(r.line_start-1,r.line_end)),"Rev270 source range");
 }
 const counts={original_inventory:249,requirements_reclassified:old.length,new_partial_assertion_anchors:ids.length,total_partial_assertion_anchored:prior.counts.total_partial_assertion_anchored+ids.length,remaining_without_direct_assertion:old.length-ids.length,remaining_with_host_or_host_model_tier:v.rows.filter(x=>x.host_assertion_applicable&&!ids.includes(x.id)).length,formal_independent_pending:249,product_tasks_closed:0,bindings_without_partial_fixture_assertion:prior.counts.bindings_without_partial_fixture_assertion};
 req(eq(counts,v.counts),"Rev270 derived counts");return counts;
}
function selftest270(v,read){
 const counts=validate270(v,read),cases=[x=>x.rows.pop(),x=>x.rows.reverse(),x=>x.anchors.pop(),x=>x.anchors[0].tier="QUALIFIED_PLANT",x=>x.anchors[1].whole_objective_executed=true,x=>x.anchors[0].source_ranges[0].source_lines[0]="forged",x=>x.model_ci[1].passed=5866,x=>x.anchors[1].job_ids.pop(),x=>x.counts.remaining_without_direct_assertion=0,x=>x.source_blobs["tools/offline_plant_model.hpp"]="bad",x=>x.rows[0].independent_acceptance=true,x=>x.physical_operation_authorized=true];
 let rejected=0;for(const mutate of cases){const x=JSON.parse(JSON.stringify(v));mutate(x);let fail=false;try{validate270(x,read)}catch{fail=true}if(!fail)throw Error("Rev270 negative accepted "+rejected);++rejected;}return {...counts,negative_cases_rejected:rejected};
}
console.log("THERMION_PLANT_EVIDENCE_LEDGER "+JSON.stringify(selftest270(j("spec/review/TECHNICAL-EVIDENCE-REV270.json"),read)));

function validate271(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const paths=["spec/review/TECHNICAL-EVIDENCE-REV270.json","spec/review/TECHNICAL-EVIDENCE-REV268.json","tools/check_host_link_exclusion.py",".github/workflows/host-link-exclusion.yml","firmware/host/tests/chain_tests.cpp","firmware/host/tests/mode_chain_tests.cpp","firmware/host/tests/local_ui_tests.cpp","firmware/host/tests/fault_journal_tests.cpp","firmware/host/tests/diagnostic_tests.cpp","spec/review/DECISIONS.json"];
 req(eq(Object.keys(v.source_blobs),paths),"Rev271 pin inventory");for(const p of paths)req(read(p).sha===v.source_blobs[p],"Rev271 source pin "+p);
 const prev=JSON.parse(read(paths[0]).content),port=JSON.parse(read(paths[1]).content),formal=JSON.parse(read(paths[9]).content);
 const old=prev.rows.filter(x=>x.disposition==="RETAINED_REQUIRED_EVIDENCE_OPEN"),gaps=port.port_rows.filter(x=>!x.partial_fixture_assertion);
 const reqId="THM-NR-23-02",commit="3cde1eca2c776f16e8af11e22363d4f424ca2c60";
 const defs=[["BIND-02",4,[[86,98],[123,148]],["thm_sensor"]],["BIND-04",4,[[46,71],[141,149],[174,180]],["thm_safety"]],["BIND-05",5,[[114,120],[238,256]],["thm_regulation"]],["BIND-11",5,[[53,85],[169,190]],["thm_safety","thm_output_gate"]],["BIND-12",4,[[46,71],[130,150]],["thm_output_gate"]],["BIND-19",6,[[88,123]],["thm_local_ui"]],["BIND-40",5,[[114,126],[238,285]],["thm_regulation","thm_heater","thm_fan"]],["BIND-43",4,[[46,56],[181,189]],["thm_safety","thm_output_gate"]],["BIND-45",6,[[45,85]],["thm_local_ui"]],["BIND-49",8,[[73,88]],["thm_diagnostics"]],["BIND-50",7,[[56,72]],["thm_safety"]]];
 const ids=defs.map(x=>x[0]),bounded=x=>x.product_acceptance===false&&x.independent_acceptance===false;
 req(v.previous_ledger.path===paths[0]&&v.previous_ledger.blob_sha===read(paths[0]).sha,"Rev271 predecessor");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev271 scope");
 const c=v.link_ci;req(c.tested_commit===commit&&c.run_id===52002376824&&c.job_id===160785407147&&c.conclusion==="success"&&c.positive===1&&c.negative_rejected===13&&c.host_ctest_passed===15&&c.symbols===76&&c.binary_sha256==="e3f38a0600423f0a3c7cabf4963bdc7df4b5a1469830143ff24dbec170739dd9"&&c.scope==="HOST_FOUNDATION_LINK_ISOLATION_ONLY"&&eq(c.failed_runs.map(x=>x.run_id),[52002060390,52002100445,52002154840,52002236057]),"Rev271 link CI");
 const a=v.assertion;req(a.id===reqId&&a.path===paths[2]&&a.blob_sha===read(paths[2]).sha&&a.tested_commit===commit&&a.run_id===c.run_id&&a.job_id===c.job_id&&a.tier==="BOUNDED_PARTIAL_HOST_BUILD_ASSERTION"&&bounded(a)&&a.whole_objective_executed===false,"Rev271 requirement anchor");
 req(eq(v.rows.map(x=>x.id),old.map(x=>x.id))&&eq(v.port_gap_rows.map(x=>x.id),gaps.map(x=>x.id))&&eq(v.port_anchors.map(x=>x.id),ids),"Rev271 coverage");
 for(const [i,x] of v.rows.entries()){const q=old[i];req(bounded(x)&&x.whole_objective_executed===false&&eq(x.required_evidence,q.required_evidence)&&x.host_assertion_applicable===q.host_assertion_applicable&&x.next_evidence===q.next_evidence&&x.disposition===(x.id===reqId?"PARTIAL_HOST_ASSERTION_ANCHORED":"RETAINED_REQUIRED_EVIDENCE_OPEN"),"Rev271 requirement disposition");}
 for(const [i,x] of v.port_gap_rows.entries()){const q=gaps[i];req(bounded(x)&&x.runtime_binding_verified===false&&x.port===q.port&&x.disposition===(ids.includes(x.id)?"PARTIAL_FIXTURE_ASSERTION_ANCHORED":"RETAINED_REQUIRED_EVIDENCE_OPEN"),"Rev271 port disposition");}
 for(const [i,x] of v.port_anchors.entries()){
  const [id,p,ranges,consumers]=defs[i],q=gaps.find(y=>y.id===id);
  req(bounded(x)&&x.runtime_binding_verified===false&&x.port===q.port&&x.provider===q.provider&&eq(x.consumers,consumers)&&consumers.every(y=>q.consumers.some(z=>z.consumer===y))&&x.path===paths[p]&&x.blob_sha===read(paths[p]).sha&&x.tested_commit==="6d95e43e995407f50fc2faca756fb119d21f2c63"&&x.run_id===51995024707&&eq(x.job_ids,[160761767431,160761767761])&&x.tier==="BOUNDED_PARTIAL_MOCK_BINDING_ASSERTION"&&eq(x.ranges,ranges)&&eq(x.source_ranges.map(r=>[r.line_start,r.line_end]),ranges),"Rev271 port anchor");
  for(const r of x.source_ranges)req(eq(r.source_lines,read(x.path).content.split("\n").slice(r.line_start-1,r.line_end)),"Rev271 source range");
 }
 const counts={original_inventory:249,requirements_reclassified:old.length,new_partial_assertion_anchors:1,total_partial_assertion_anchored:prev.counts.total_partial_assertion_anchored+1,remaining_without_direct_assertion:old.length-1,remaining_with_host_or_host_model_tier:v.rows.filter(x=>x.host_assertion_applicable&&x.id!==reqId).length,formal_independent_pending:249,product_tasks_closed:0,new_binding_anchors:ids.length,bindings_with_partial_fixture_assertion:port.counts.bindings_with_partial_fixture_assertion+ids.length,bindings_without_partial_fixture_assertion:gaps.length-ids.length};
 req(eq(counts,v.counts),"Rev271 derived counts");return counts;
}
function selftest271(v,read){
 const counts=validate271(v,read),cases=[x=>x.rows.pop(),x=>x.port_gap_rows.pop(),x=>x.port_anchors.reverse(),x=>x.port_anchors[0].consumers.push("thm_runtime"),x=>x.port_anchors[4].runtime_binding_verified=true,x=>x.port_anchors[0].source_ranges[0].source_lines[0]="forged",x=>x.link_ci.negative_rejected=12,x=>x.link_ci.binary_sha256="bad",x=>x.link_ci.failed_runs.pop(),x=>x.assertion.tier="PRODUCT",x=>x.assertion.whole_objective_executed=true,x=>x.counts.bindings_without_partial_fixture_assertion=0,x=>x.source_blobs["tools/check_host_link_exclusion.py"]="bad",x=>x.physical_operation_authorized=true];
 let rejected=0;for(const mutate of cases){const x=JSON.parse(JSON.stringify(v));mutate(x);let fail=false;try{validate271(x,read)}catch{fail=true}if(!fail)throw Error("Rev271 negative accepted "+rejected);++rejected;}return {...counts,negative_cases_rejected:rejected};
}
console.log("THERMION_HOST_LINK_BINDING_LEDGER "+JSON.stringify(selftest271(j("spec/review/TECHNICAL-EVIDENCE-REV271.json"),read)));

function validate272(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const paths=["spec/review/TECHNICAL-EVIDENCE-REV271.json","spec/review/TECHNICAL-EVIDENCE-REV268.json","spec/review/DECISIONS.json","firmware/network_mock/tests/auth_api_tests.cpp","firmware/network_mock/tests/tls_tests.cpp","firmware/full_mock/dependency-reference-rev231.json"];
 req(eq(Object.keys(v.source_blobs),paths),"Rev272 source inventory");for(const p of paths)req(read(p).sha===v.source_blobs[p],"Rev272 pin "+p);
 const prev=JSON.parse(read(paths[0]).content),port=JSON.parse(read(paths[1]).content),formal=JSON.parse(read(paths[2]).content),dep=JSON.parse(read(paths[5]).content);
 const old=prev.rows.filter(x=>x.disposition==="RETAINED_REQUIRED_EVIDENCE_OPEN"),gaps=prev.port_gap_rows.filter(x=>x.disposition==="RETAINED_REQUIRED_EVIDENCE_OPEN");
 const defs=[["THM-NR-19-01",[0]],["THM-NR-19-02",[1,2,4]],["THM-NR-22-05",[3]]],portDefs=[["BIND-21",4,[[98,117]],["thm_http","thm_mqtt"]],["BIND-22",3,[[19,57]],["thm_api"]],["BIND-56",4,[[98,130]],["thm_tls","thm_http","thm_mqtt","thm_websocket"]]];
 const ids=defs.map(x=>x[0]),pids=portDefs.map(x=>x[0]),bounded=x=>x.product_acceptance===false&&x.independent_acceptance===false;
 req(v.previous_ledger.path===paths[0]&&v.previous_ledger.blob_sha===read(paths[0]).sha&&formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev272 scope");
 req(eq(v.rows.map(x=>x.id),old.map(x=>x.id))&&eq(v.port_gap_rows.map(x=>x.id),gaps.map(x=>x.id))&&eq(v.anchors.map(x=>x.id),ids)&&eq(v.port_anchors.map(x=>x.id),pids),"Rev272 coverage");
 const markers=["THERMION_FULL_MOCK_STATIC_BUDGET","THERMION_FULL_MOCK_MATCHED_PACKED","THERMION_FULL_MOCK_PARTITION_BUDGET","THERMION_FULL_MOCK_DEPENDENCY_GUARD","THERMION_FULL_MOCK_MATCHED_PACKED"];
 req(v.build_records.length===5,"Rev272 build records");
 for(const [i,x] of v.build_records.entries()){const historic=i===4;req(x.marker===markers[i]&&x.tested_commit===(historic?"576d45f76b47c1d221434e5881ec490e786b7b87":"ff0a55bbfb726e6f8fdb6100f6c4aacfb1226c97")&&x.run_id===(historic?51882341474:51960395028)&&x.job_id===(historic?160404401406:160652096556),"Rev272 build identity");}
 const [stat,pair,part,dependency,priorPair]=v.build_records.map(x=>x.observed),hash=x=>typeof x==="string"&&/^[a-f0-9]{64}$/.test(x);
 req(stat.total_function_limits===343&&stat.shared_function_limits+stat.extension_function_limits===343&&stat.section_limits===12&&stat.regressions===0&&stat.product_budget===false&&stat.runtime_measured===false,"Rev272 static budget");
 for(const [i,p] of [pair,priorPair].entries()){req(p.scope==="SAME_INVOCATION_BOUNDED_MOCK_APP_PAIR_ONLY"&&p.artifacts_retained===false&&p.product_image_measured===false&&p.runtime_measured===false&&p.physical_operation_authorized===false&&p.partition_capacity_verified===false&&p.baseline.image_bytes===(i?156288:156112)&&p.full.image_bytes===(i?170096:169920)&&p.delta_bytes===p.full.image_bytes-p.baseline.image_bytes&&p.delta_bytes===13808,"Rev272 packed pair");for(const a of [p.baseline,p.full])req(a.profile===12&&a.appended_hash_verified===true&&a.embedded_elf_sha256_verified===true&&hash(a.elf_sha256)&&hash(a.image_sha256),"Rev272 packed identity");}
 req(part.scope==="SDK_GENERATED_MOCK_SINGLE_APP_PARTITION_ONLY"&&part.mock_partition_capacity_verified===true&&part.product_image_measured===false&&part.device_geometry_verified===false&&part.write_authorized===false&&part.physical_operation_authorized===false&&part.authenticated===false&&part.runtime_measured===false&&part.app_capacity_bytes===1048576&&part.baseline_image_bytes===pair.baseline.image_bytes&&part.full_image_bytes===pair.full.image_bytes&&part.baseline_remaining_bytes===part.app_capacity_bytes-part.baseline_image_bytes&&part.full_remaining_bytes===part.app_capacity_bytes-part.full_image_bytes&&part.table.write_authorized===false&&hash(part.table.table_sha256),"Rev272 partition");
 req(dependency.baseline_units_verified===Object.keys(dep.baseline).length&&dependency.full_units_verified===Object.keys(dep.full).length&&dependency.baseline_units_verified===41&&dependency.full_units_verified===57&&dependency.baseline_project_input_records===Object.values(dep.baseline).reduce((n,x)=>n+x.length,0)&&dependency.full_project_input_records===Object.values(dep.full).reduce((n,x)=>n+x.length,0)&&dependency.direct_module_edges_verified===false&&dependency.product_isolation_verified===false&&dependency.regressions===0&&dependency.reference_commit===dep.tested_commit&&dependency.reference_job_id===dep.job_id&&dependency.reference_run_id===dep.run_id,"Rev272 dependency");
 for(const [i,x] of v.anchors.entries())req(bounded(x)&&x.whole_objective_executed===false&&x.tier==="BOUNDED_PARTIAL_BUILD_ASSERTION"&&eq(x.receipt_indexes,defs[i][1]),"Rev272 build anchor");
 for(const [i,x] of v.rows.entries()){const q=old[i];req(bounded(x)&&x.whole_objective_executed===false&&eq(x.required_evidence,q.required_evidence)&&x.host_assertion_applicable===q.host_assertion_applicable&&x.next_evidence===q.next_evidence&&x.disposition===(ids.includes(x.id)?"PARTIAL_BUILD_ASSERTION_ANCHORED":"RETAINED_REQUIRED_EVIDENCE_OPEN"),"Rev272 requirement disposition");}
 for(const [i,x] of v.port_gap_rows.entries()){const q=gaps[i];req(bounded(x)&&x.runtime_binding_verified===false&&x.port===q.port&&x.disposition===(pids.includes(x.id)?"PARTIAL_FIXTURE_ASSERTION_ANCHORED":"RETAINED_REQUIRED_EVIDENCE_OPEN"),"Rev272 port disposition");}
 for(const [i,x] of v.port_anchors.entries()){
  const [id,p,ranges,consumers]=portDefs[i],q=port.port_rows.find(y=>y.id===id);
  req(bounded(x)&&x.runtime_binding_verified===false&&x.port===q.port&&x.provider===q.provider&&eq(x.consumers,consumers)&&consumers.every(y=>q.consumers.some(z=>z.consumer===y))&&x.path===paths[p]&&x.blob_sha===read(paths[p]).sha&&x.tested_commit==="6d95e43e995407f50fc2faca756fb119d21f2c63"&&x.run_id===51995024707&&eq(x.job_ids,[160761767431,160761767761])&&x.tier==="BOUNDED_PARTIAL_MOCK_BINDING_ASSERTION"&&eq(x.ranges,ranges)&&eq(x.source_ranges.map(r=>[r.line_start,r.line_end]),ranges),"Rev272 port anchor");
  for(const r of x.source_ranges)req(eq(r.source_lines,read(x.path).content.split("\n").slice(r.line_start-1,r.line_end)),"Rev272 source range");
 }
 const counts={original_inventory:249,requirements_reclassified:old.length,new_partial_assertion_anchors:ids.length,total_partial_assertion_anchored:prev.counts.total_partial_assertion_anchored+ids.length,remaining_without_direct_assertion:old.length-ids.length,remaining_with_host_or_host_model_tier:v.rows.filter(x=>x.host_assertion_applicable&&!ids.includes(x.id)).length,formal_independent_pending:249,product_tasks_closed:0,new_binding_anchors:pids.length,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+pids.length,bindings_without_partial_fixture_assertion:gaps.length-pids.length};
 req(eq(counts,v.counts),"Rev272 derived counts");return counts;
}
function selftest272(v,read){
 const counts=validate272(v,read),cases=[x=>x.rows.pop(),x=>x.port_gap_rows.pop(),x=>x.anchors[0].receipt_indexes.push(3),x=>x.anchors[1].whole_objective_executed=true,x=>x.build_records[0].observed.total_function_limits=344,x=>x.build_records[1].observed.delta_bytes=0,x=>x.build_records[1].observed.full.image_sha256="bad",x=>x.build_records[2].observed.write_authorized=true,x=>x.build_records[2].observed.full_remaining_bytes++,x=>x.build_records[3].observed.product_isolation_verified=true,x=>x.build_records[4].job_id=1,x=>x.port_anchors[0].consumers.push("thm_websocket"),x=>x.port_anchors[2].source_ranges[0].source_lines[0]="forged",x=>x.port_anchors[1].runtime_binding_verified=true,x=>x.counts.remaining_without_direct_assertion=0,x=>x.physical_operation_authorized=true];
 let rejected=0;for(const mutate of cases){const x=JSON.parse(JSON.stringify(v));mutate(x);let fail=false;try{validate272(x,read)}catch{fail=true}if(!fail)throw Error("Rev272 negative accepted "+rejected);++rejected;}return {...counts,negative_cases_rejected:rejected};
}
console.log("THERMION_BUILD_BINDING_LEDGER "+JSON.stringify(selftest272(j("spec/review/TECHNICAL-EVIDENCE-REV272.json"),read)));

function validate273(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b),hash=x=>typeof x==="string"&&/^[a-f0-9]{64}$/.test(x);
 const paths=["spec/review/TECHNICAL-EVIDENCE-REV272.json","spec/review/DECISIONS.json","WF03-LINK-RECEIPT.json","WF03-REPRO-RECEIPT.json","firmware/update_mock/tests/test_slot_fit.py","WF04-TARGET-MOCK-STATIC-BASELINE-RECEIPT.json"];
 req(eq(Object.keys(v.source_blobs),paths),"Rev273 source inventory");for(const p of paths)req(read(p).sha===v.source_blobs[p],"Rev273 source pin "+p);
 const [prev,formal,link,repro]=paths.slice(0,4).map(p=>JSON.parse(read(p).content)),old=prev.rows.filter(x=>x.disposition==="RETAINED_REQUIRED_EVIDENCE_OPEN"),gaps=prev.port_gap_rows.filter(x=>x.disposition==="RETAINED_REQUIRED_EVIDENCE_OPEN");
 const defs=[["THM-NR-22-01",[0]],["THM-NR-22-02",[0]],["THM-NR-22-04",[1]],["THM-NR-15-04",[2]]],ids=defs.map(x=>x[0]),bounded=x=>x.product_acceptance===false&&x.independent_acceptance===false;
 req(v.previous_ledger.path===paths[0]&&v.previous_ledger.blob_sha===read(paths[0]).sha&&formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev273 scope");
 req(eq(v.rows.map(x=>x.id),old.map(x=>x.id))&&eq(v.port_gap_rows,gaps)&&eq(v.anchors.map(x=>x.id),ids),"Rev273 coverage");
 const rec=v.records;
 req(rec.length===3,"Rev273 receipt count");
 const expect=[["0d060068d70c19f92bbb6fdbca85f1c47b47bc68",51709716298,[159850739374],"WF03_LINK_PAIR","ACTUAL_HISTORICAL_SDK_LINK"],["6560565417f5ed129e1b58d0bf04544dd37dc80d",51711319413,[159855932017],"WF03_REPRO_RESULT","ACTUAL_HISTORICAL_SDK_COPY_REPRO"],["9283606692e0787091176f07dbccb3e934d9f1c3",51858210703,[160326771625],undefined,"ACTUAL_HISTORICAL_OFFLINE_TEST"]];
 for(const [i,r] of rec.entries()){const [commit,run,jobs,marker,tier]=expect[i];req(r.path===paths[i+2]&&r.blob_sha===read(r.path).sha&&r.tested_commit===commit&&r.run_id===run&&eq(r.job_ids,jobs)&&r.marker===marker&&r.tier===tier,"Rev273 receipt identity");}
 req(link.tested_commit===rec[0].tested_commit&&link.run_id===rec[0].run_id&&link.job_id===rec[0].job_ids[0]&&link.observed_conclusion==="success"&&link.evidence.checkout_verified===true&&link.independent_review===false&&link.product_tasks_closed===0&&link.sdk_commit==="051e4c4eb20346e043cdd47bc388fde75ff8af63","Rev273 SDK scope");
 const p=link.evidence.pair;
 for(const n of ["newlib","picolibc"]){const x=p[n];req(x.effective_cpp_standard==="gnu++23"&&x.elf_class==="ELF32"&&x.elf_type==="EXEC"&&x.machine==="RISC-V"&&x.profile===n.toUpperCase()&&x.product_image===false&&x.target_executed===false&&hash(x.elf_sha256)&&hash(x.map_sha256)&&hash(x.sdkconfig_sha256)&&hash(x.probe_sha256),"Rev273 SDK pair");}
 req(p.newlib.probe_sha256===p.picolibc.probe_sha256&&p.newlib.sdkconfig_sha256!==p.picolibc.sdkconfig_sha256&&p.newlib.elf_sha256!==p.picolibc.elf_sha256,"Rev273 paired source identity");
 for(const k of ["text","data","bss"])req(link.comparison.picolibc_minus_newlib_bytes[k]===p.picolibc.elf_size_categories[k]-p.newlib.elf_size_categories[k],"Rev273 size delta");
 req(link.comparison.elf_file_byte_delta===p.picolibc.elf_file_bytes-p.newlib.elf_file_bytes,"Rev273 ELF delta");
 req(repro.tested_commit===rec[1].tested_commit&&repro.run_id===rec[1].run_id&&repro.job_id===rec[1].job_ids[0]&&repro.observed_conclusion==="success"&&repro.evidence.checkout_verified===true&&repro.expected_attempts===4&&repro.sdk_commit===link.sdk_commit&&repro.evidence.result.all_elf_equal===true&&repro.evidence.result.probe_sha256===p.newlib.probe_sha256&&repro.read_only_inspection_refinement.raw_build_evidence==="NOT_YET_RUN","Rev273 reproducibility scope");
 for(const n of ["NEWLIB","PICOLIBC"]){const x=repro.evidence.result.profiles[n];req(x.elf_equal===true&&x.appdesc_equal===true&&x.different_file_byte_positions===0&&x.different_section_records.length===0,"Rev273 repeated ELF");for(const k of ["app.elf","app.map","appdesc.bin","sdkconfig"]){const h=x.hashes[k];req(h.length===2&&hash(h[0])&&h[0]===h[1],"Rev273 repeated digest");}}
 req(rec[2].test_methods===9&&rec[2].line_start===26&&rec[2].line_end===68&&eq(rec[2].source_lines,read(paths[4]).content.split("\n").slice(25,68)),"Rev273 slot fit evidence");
 for(const [i,x] of v.anchors.entries())req(bounded(x)&&x.whole_objective_executed===false&&x.tier==="BOUNDED_PARTIAL_BUILD_ASSERTION"&&eq(x.receipt_indexes,defs[i][1]),"Rev273 anchor");
 for(const [i,x] of v.rows.entries()){const q=old[i];req(bounded(x)&&x.whole_objective_executed===false&&eq(x.required_evidence,q.required_evidence)&&x.host_assertion_applicable===q.host_assertion_applicable&&x.next_evidence===q.next_evidence&&x.disposition===(ids.includes(x.id)?"PARTIAL_BUILD_ASSERTION_ANCHORED":"RETAINED_REQUIRED_EVIDENCE_OPEN"),"Rev273 requirement disposition");}
 const counts={original_inventory:249,requirements_reclassified:old.length,new_partial_assertion_anchors:ids.length,total_partial_assertion_anchored:prev.counts.total_partial_assertion_anchored+ids.length,remaining_without_direct_assertion:old.length-ids.length,remaining_with_host_or_host_model_tier:v.rows.filter(x=>x.host_assertion_applicable&&!ids.includes(x.id)).length,remaining_with_build_tier:v.rows.filter(x=>x.required_evidence.includes("build")&&!ids.includes(x.id)).length,formal_independent_pending:249,product_tasks_closed:0,new_binding_anchors:0,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion,bindings_without_partial_fixture_assertion:gaps.length};
 req(eq(counts,v.counts),"Rev273 derived counts");return counts;
}
function selftest273(v,read){
 const counts=validate273(v,read),cases=[x=>x.rows.pop(),x=>x.port_gap_rows.pop(),x=>x.records[0].job_ids[0]=1,x=>x.records[1].tier="PRODUCT_REPRO",x=>x.records[2].source_lines[0]="forged",x=>x.records[2].test_methods=8,x=>x.anchors[0].receipt_indexes=[1],x=>x.anchors[1].product_acceptance=true,x=>x.anchors[2].whole_objective_executed=true,x=>x.rows[0].independent_acceptance=true,x=>x.counts.remaining_with_build_tier=0,x=>x.source_blobs["WF03-LINK-RECEIPT.json"]="bad",x=>x.physical_operation_authorized=true];
 let rejected=0;for(const mutate of cases){const x=JSON.parse(JSON.stringify(v));mutate(x);let fail=false;try{validate273(x,read)}catch{fail=true}if(!fail)throw Error("Rev273 negative accepted "+rejected);++rejected;}
 const receiptCases=[["WF03-LINK-RECEIPT.json",x=>x.evidence.pair.newlib.effective_cpp_standard="gnu++17"],["WF03-LINK-RECEIPT.json",x=>x.evidence.pair.picolibc.probe_sha256="0".repeat(64)],["WF03-LINK-RECEIPT.json",x=>x.comparison.picolibc_minus_newlib_bytes.text=0],["WF03-REPRO-RECEIPT.json",x=>x.read_only_inspection_refinement.raw_build_evidence="VERIFIED"],["WF03-REPRO-RECEIPT.json",x=>x.evidence.result.profiles.NEWLIB.hashes["app.elf"][1]="0".repeat(64)]];
 for(const [p,mutate] of receiptCases){const altered=JSON.parse(read(p).content);mutate(altered);let fail=false;try{validate273(v,q=>q===p?{...read(q),content:JSON.stringify(altered)}:read(q))}catch{fail=true}if(!fail)throw Error("Rev273 altered receipt accepted "+rejected);++rejected;}
 return {...counts,negative_cases_rejected:rejected};
}
console.log("THERMION_SDK_RECOVERY_LEDGER "+JSON.stringify(selftest273(j("spec/review/TECHNICAL-EVIDENCE-REV273.json"),read)));

function validate274(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const paths=["spec/review/TECHNICAL-EVIDENCE-REV273.json","spec/review/TECHNICAL-EVIDENCE-REV268.json","spec/review/DECISIONS.json","tools/test_unavailable_bindings.cpp",".github/workflows/unavailable-bindings.yml","WF04-TARGET-MOCK-STATIC-BASELINE-RECEIPT.json","spec/review/TECHNICAL-EVIDENCE-REV271.json"];
 req(eq(Object.keys(v.source_blobs),paths),"Rev274 source inventory");for(const p of paths)req(read(p).sha===v.source_blobs[p],"Rev274 source pin "+p);
 const [prev,port,formal]=paths.slice(0,3).map(p=>JSON.parse(read(p).content)),tr=JSON.parse(read(paths[5]).content),hl=JSON.parse(read(paths[6]).content);
 const old=prev.rows.filter(x=>x.disposition==="RETAINED_REQUIRED_EVIDENCE_OPEN"),gaps=prev.port_gap_rows,reqId="THM-NR-08-03",commit="b81e583e47db2c7ee22e55cd21a7bc73f586cc5b";
 const defs=[["BIND-03",[[50,59],[79,96]],["thm_sensor"]],["BIND-18",[[39,44],[69,72]],["thm_config"]],["BIND-44",[[29,35],[60,68]],["thm_safety","thm_output_gate"]],["BIND-46",[[45,45],[73,76],[97,100]],["thm_local_ui"]]],ids=defs.map(x=>x[0]),bounded=x=>x.product_acceptance===false&&x.independent_acceptance===false;
 req(v.previous_ledger.path===paths[0]&&v.previous_ledger.blob_sha===read(paths[0]).sha&&formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev274 scope");
 req(eq(v.rows.map(x=>x.id),old.map(x=>x.id))&&eq(v.port_gap_rows.map(x=>x.id),gaps.map(x=>x.id))&&eq(v.port_anchors.map(x=>x.id),ids),"Rev274 coverage");
 req(eq(v.binding_ci,[{tested_commit:"990392305502d5c4512589f0c82a5f7d4e391d27",run_id:52005833103,job_ids:[160796472984,160796473308],checks_per_profile:194},{tested_commit:commit,run_id:52005959885,job_ids:[160796882224,160796882613],checks_per_profile:202}]),"Rev274 CI identity");
 const b=v.backend_evidence,o=b.owner_audit;
 req(b.target_receipt===paths[5]&&b.target_run_id===tr.run_id&&b.target_job_id===tr.job_id&&b.target_tested_commit===tr.tested_commit&&b.target_scope===tr.link.scope&&tr.link.scope==="UNAVAILABLE_PROVIDER_LINK_ONLY"&&tr.link.product_link_accepted===false&&tr.link.physical_operation_authorized===false&&tr.link.passed===true&&b.first_party_units===Object.keys(tr.link.first_party).length&&b.host_link_run_id===hl.link_ci.run_id&&b.host_link_negative_rejected===hl.link_ci.negative_rejected,"Rev274 backend receipts");
 req(eq(o,{tested_commit:"acc5ce201f87f077f572f1fe62c8bad11fa919af",run_id:51963217730,job_id:160660998965,scope:"REFERENCE_TRANSITIVE_PROJECT_OWNER_AUDIT_ONLY",baseline_physical_provider_paths:0,full_physical_provider_paths:0,baseline_candidate_edges:45,full_candidate_edges:69,final_link_resolution_verified:false,product_isolation_verified:false}),"Rev274 owner audit scope");
 req(v.assertion.id===reqId&&v.assertion.tier==="BOUNDED_PARTIAL_BUILD_ASSERTION"&&v.assertion.whole_objective_executed===false&&bounded(v.assertion),"Rev274 requirement anchor");
 for(const [i,x] of v.rows.entries()){const q=old[i];req(bounded(x)&&x.whole_objective_executed===false&&eq(x.required_evidence,q.required_evidence)&&x.host_assertion_applicable===q.host_assertion_applicable&&x.next_evidence===q.next_evidence&&x.disposition===(x.id===reqId?"PARTIAL_BUILD_ASSERTION_ANCHORED":"RETAINED_REQUIRED_EVIDENCE_OPEN"),"Rev274 requirement disposition");}
 for(const [i,x] of v.port_gap_rows.entries()){const q=gaps[i];req(bounded(x)&&x.runtime_binding_verified===false&&x.port===q.port&&x.disposition===(ids.includes(x.id)?"PARTIAL_FIXTURE_ASSERTION_ANCHORED":"RETAINED_REQUIRED_EVIDENCE_OPEN"),"Rev274 port disposition");}
 for(const [i,x] of v.port_anchors.entries()){
  const [id,ranges,consumers]=defs[i],q=port.port_rows.find(y=>y.id===id);
  req(bounded(x)&&x.runtime_binding_verified===false&&x.port===q.port&&x.provider===q.provider&&eq(x.consumers,consumers)&&consumers.every(y=>q.consumers.some(z=>z.consumer===y))&&x.path===paths[3]&&x.blob_sha===read(paths[3]).sha&&x.tested_commit===commit&&x.run_id===52005959885&&eq(x.job_ids,[160796882224,160796882613])&&x.tier==="BOUNDED_PARTIAL_UNAVAILABLE_PROVIDER_BINDING_ASSERTION"&&eq(x.ranges,ranges)&&eq(x.source_ranges.map(r=>[r.line_start,r.line_end]),ranges),"Rev274 port anchor");
  for(const r of x.source_ranges)req(eq(r.source_lines,read(x.path).content.split("\n").slice(r.line_start-1,r.line_end)),"Rev274 source range");
 }
 const counts={original_inventory:249,requirements_reclassified:old.length,new_partial_assertion_anchors:1,total_partial_assertion_anchored:prev.counts.total_partial_assertion_anchored+1,remaining_without_direct_assertion:old.length-1,remaining_with_host_or_host_model_tier:v.rows.filter(x=>x.host_assertion_applicable&&x.id!==reqId).length,remaining_with_build_tier:v.rows.filter(x=>x.required_evidence.includes("build")&&x.id!==reqId).length,formal_independent_pending:249,product_tasks_closed:0,new_binding_anchors:ids.length,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+ids.length,bindings_without_partial_fixture_assertion:gaps.length-ids.length};
 req(eq(counts,v.counts),"Rev274 derived counts");return counts;
}
function selftest274(v,read){
 const counts=validate274(v,read),cases=[x=>x.rows.pop(),x=>x.port_gap_rows.pop(),x=>x.port_anchors.reverse(),x=>x.port_anchors[0].source_ranges[1].source_lines[0]="forged",x=>x.port_anchors[2].consumers.pop(),x=>x.port_anchors[3].runtime_binding_verified=true,x=>x.binding_ci[1].checks_per_profile=194,x=>x.binding_ci[1].job_ids.pop(),x=>x.backend_evidence.owner_audit.final_link_resolution_verified=true,x=>x.backend_evidence.owner_audit.full_physical_provider_paths=1,x=>x.backend_evidence.target_scope="PRODUCT",x=>x.assertion.whole_objective_executed=true,x=>x.rows[0].independent_acceptance=true,x=>x.counts.remaining_with_build_tier=0,x=>x.source_blobs["tools/test_unavailable_bindings.cpp"]="bad",x=>x.physical_operation_authorized=true];
 let rejected=0;for(const mutate of cases){const x=JSON.parse(JSON.stringify(v));mutate(x);let fail=false;try{validate274(x,read)}catch{fail=true}if(!fail)throw Error("Rev274 negative accepted "+rejected);++rejected;}return {...counts,negative_cases_rejected:rejected};
}
console.log("THERMION_UNAVAILABLE_BINDING_LEDGER "+JSON.stringify(selftest274(j("spec/review/TECHNICAL-EVIDENCE-REV274.json"),read)));

function validate275(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const paths=["spec/review/TECHNICAL-EVIDENCE-REV274.json","spec/review/DECISIONS.json","tools/check_execution_context.py","tools/test_hal_lifetime.cpp",".github/workflows/execution-context.yml","firmware/target_mock/components/thm_hal/include/thm/mock_hal.hpp"];
 req(eq(Object.keys(v.source_blobs),paths),"Rev275 source inventory");for(const p of paths)req(read(p).sha===v.source_blobs[p],"Rev275 source pin "+p);
 const prev=JSON.parse(read(paths[0]).content),formal=JSON.parse(read(paths[1]).content),old=prev.rows.filter(x=>x.disposition==="RETAINED_REQUIRED_EVIDENCE_OPEN"),gaps=prev.port_gap_rows.filter(x=>x.disposition==="RETAINED_REQUIRED_EVIDENCE_OPEN"),id="THM-NR-03-04",bounded=x=>x.product_acceptance===false&&x.independent_acceptance===false;
 req(v.previous_ledger.path===paths[0]&&v.previous_ledger.blob_sha===read(paths[0]).sha&&formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev275 scope");
 req(eq(v.rows.map(x=>x.id),old.map(x=>x.id))&&eq(v.port_gap_rows,gaps),"Rev275 coverage");
 const ci=v.context_ci,ident=[["c125942f15ed8f339770a239e437fe45b3f57e4e",52006903613,160799883573,5],["1b149237b3fa9c688229d3fc9903f8dca072dcaf",52007103217,160800525245,7]];
 req(ci.length===2,"Rev275 context run count");
 for(const [i,c] of ci.entries()){
  const [commit,run,job,negative]=ident[i],o=c.observed;
  req(c.tested_commit===commit&&c.run_id===run&&c.job_id===job&&o.parser_negative_rejected===negative&&o.root==="main"&&o.scope==="HOST_X86_64_GENERATED_DIRECT_TRANSFER_OBSERVATION_ONLY"&&o.complete_context_verified===false&&o.target_timing_measured===false&&o.product_acceptance===false,"Rev275 context identity/scope");
  req(o.elf_sha256==="682ae736a9d817a594c71ffef1c3ebec7d56e889c27b6faec26e1ea7215046bc"&&o.reachable_entries.length===33&&new Set(o.reachable_entries).size===33&&o.direct_transfers.length===48&&new Set(o.direct_transfers.map(x=>JSON.stringify(x))).size===48&&eq(o.indirect_sites,[["_ZNK3thm9ClockPort3nowEv",6270,"call"]])&&o.unresolved_sites.length===0&&eq(o.external_plt_boundaries,["_ZSt21__glibcxx_assert_failPKciS0_S0_@plt","__stack_chk_fail@plt"]),"Rev275 context boundaries");
  req(o.reachable_entries.includes("main")&&o.direct_transfers.every(x=>x.length===3&&o.reachable_entries.includes(x[0])&&o.reachable_entries.includes(x[1]))&&o.external_plt_boundaries.every(x=>o.reachable_entries.includes(x)),"Rev275 transfer endpoints");
 }
 req(eq({...ci[0].observed,parser_negative_rejected:7},ci[1].observed),"Rev275 same generated observations");
 const h=v.hal_fix,commit="2317fb8fa2fedd4057c5ac445db20202b99457d4";
 req(h.commit===commit&&h.regression_commit===commit&&h.path===paths[5]&&h.blob_sha===read(paths[5]).sha&&h.compile_time_checks===4&&read(paths[5]).content.includes("MockHal(MockBoard const&&)=delete;")&&eq(h.binding_regression,{run_id:52006814625,job_ids:[160799601171,160799601431],checks_per_profile:202}),"Rev275 HAL lifetime");
 req(eq(h.regressions.map(x=>x.run_id),[52006814610,52006814620,52006814625,52006814669,52006814684,52006814693,52006814745])&&h.regressions.every(x=>x.status==="completed"&&x.conclusion==="success"),"Rev275 HAL regression evidence");
 req(v.assertion.id===id&&v.assertion.tier==="BOUNDED_PARTIAL_HOST_GENERATED_BUILD_ASSERTION"&&v.assertion.whole_objective_executed===false&&bounded(v.assertion),"Rev275 anchor scope");
 for(const [i,x] of v.rows.entries()){const q=old[i];req(bounded(x)&&x.whole_objective_executed===false&&eq(x.required_evidence,q.required_evidence)&&x.host_assertion_applicable===q.host_assertion_applicable&&x.next_evidence===q.next_evidence&&x.disposition===(x.id===id?"PARTIAL_BUILD_ASSERTION_ANCHORED":"RETAINED_REQUIRED_EVIDENCE_OPEN"),"Rev275 disposition");}
 const counts={original_inventory:249,requirements_reclassified:old.length,new_partial_assertion_anchors:1,total_partial_assertion_anchored:prev.counts.total_partial_assertion_anchored+1,remaining_without_direct_assertion:old.length-1,remaining_with_host_or_host_model_tier:v.rows.filter(x=>x.host_assertion_applicable&&x.id!==id).length,remaining_with_build_tier:v.rows.filter(x=>x.required_evidence.includes("build")&&x.id!==id).length,formal_independent_pending:249,product_tasks_closed:0,new_binding_anchors:0,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion,bindings_without_partial_fixture_assertion:gaps.length};
 req(eq(v.counts,counts),"Rev275 derived counts");return counts;
}
function selftest275(v,read){
 const counts=validate275(v,read),cases=[x=>x.rows.pop(),x=>x.port_gap_rows.pop(),x=>x.context_ci[1].observed.indirect_sites.pop(),x=>x.context_ci[1].observed.external_plt_boundaries.pop(),x=>x.context_ci[1].observed.direct_transfers[0][1]="invented",x=>x.context_ci[1].observed.target_timing_measured=true,x=>x.context_ci[0].observed.complete_context_verified=true,x=>x.context_ci[1].observed.elf_sha256="0".repeat(64),x=>x.context_ci[1].job_id=1,x=>x.hal_fix.compile_time_checks=3,x=>x.hal_fix.regressions.pop(),x=>x.hal_fix.regressions[0].conclusion="failure",x=>x.assertion.whole_objective_executed=true,x=>x.rows[0].product_acceptance=true,x=>x.counts.remaining_without_direct_assertion=0,x=>x.physical_operation_authorized=true];
 let n=0;for(const mutate of cases){const x=JSON.parse(JSON.stringify(v));mutate(x);let rejected=false;try{validate275(x,read)}catch{rejected=true}if(!rejected)throw Error("Rev275 accepted invalid case "+n);++n;}return {...counts,negative_cases_rejected:n};
}
console.log("THERMION_EXECUTION_CONTEXT_LEDGER "+JSON.stringify(selftest275(j("spec/review/TECHNICAL-EVIDENCE-REV275.json"),read)));

function validate276(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const paths=["spec/review/TECHNICAL-EVIDENCE-REV275.json","spec/review/DECISIONS.json","spec/MODULE-PORTS.json","firmware/host/components/thm_local_ui/include/thm/mock_local_indicator.hpp","tools/test_local_indicator_binding.cpp",".github/workflows/local-indicator-binding.yml","firmware/host/components/thm_local_ui/mock_local_ui.cpp","firmware/host/components/thm_diagnostics/mock_diagnostics.cpp"];
 req(eq(Object.keys(v.source_blobs),paths),"Rev276 source inventory");for(const p of paths)req(read(p).sha===v.source_blobs[p],"Rev276 source pin "+p);
 const prev=JSON.parse(read(paths[0]).content),formal=JSON.parse(read(paths[1]).content),port=JSON.parse(read(paths[2]).content).bindings[46],id="BIND-47";
 req(v.schema_version===1&&v.revision===276&&v.scope==="SAME_AGENT_HOST_ONLY_LOCAL_INDICATOR_FIXTURE"&&v.tested_commit==="e6c0ac202054db1f4ea950a6f0528ed1e11f4eef"&&v.previous_ledger.path===paths[0]&&v.previous_ledger.blob_sha===read(paths[0]).sha,"Rev276 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev276 formal scope");
 req(port.id==="local_indicator"&&port.provider==="fixture:host_input"&&eq(port.consumers,["thm_local_ui"])&&eq(port.profiles,["host_mock"]),"Rev276 declared host binding");
 const b=v.binding;
 req(b.id===id&&b.port===port.id&&b.provider===port.provider&&b.consumer===port.consumers[0]&&b.disposition==="PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"&&b.runtime_binding_verified===false&&b.product_acceptance===false&&b.independent_acceptance===false,"Rev276 binding scope");
 req(prev.port_gap_rows.filter(x=>x.id===id).length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!==id))&&v.port_gap_rows.some(x=>x.id==="BIND-48"),"Rev276 gap conservation");
 req(v.ci.run_id===52008463770&&eq(v.ci.jobs,[{id:160804958929,profile:"OFF",checks:14,conclusion:"success",checkout_verified:true},{id:160804959132,profile:"ON",checks:14,conclusion:"success",checkout_verified:true}])&&v.ci.compile_time_checks_per_profile===2&&v.ci.warning_and_sanitizer_error_markers===0,"Rev276 CI identity");
 const counts={...prev.counts,requirements_reclassified:0,new_partial_assertion_anchors:0,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};
 req(eq(v.counts,counts),"Rev276 derived counts");return counts;
}
function selftest276(v,read){
 const counts=validate276(v,read),cases=[x=>x.source_blobs["tools/test_local_indicator_binding.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.binding.id="BIND-48",x=>x.binding.provider="thm_hal",x=>x.binding.runtime_binding_verified=true,x=>x.binding.independent_acceptance=true,x=>x.binding.product_acceptance=true,x=>x.port_gap_rows.pop(),x=>x.port_gap_rows=x.port_gap_rows.filter(y=>y.id!=="BIND-48"),x=>x.ci.jobs.pop(),x=>x.ci.jobs[0].checks=15,x=>x.ci.jobs[1].conclusion="failure",x=>x.ci.jobs[1].checkout_verified=false,x=>x.counts.formal_independent_pending=248,x=>x.counts.bindings_without_partial_fixture_assertion=38,x=>x.physical_operation_authorized=true];
 let n=0;for(const mutate of cases){const x=JSON.parse(JSON.stringify(v));mutate(x);let rejected=false;try{validate276(x,read)}catch{rejected=true}if(!rejected)throw Error("Rev276 accepted invalid case "+n);++n;}return {...counts,negative_cases_rejected:n};
}
console.log("THERMION_LOCAL_INDICATOR_LEDGER "+JSON.stringify(selftest276(j("spec/review/TECHNICAL-EVIDENCE-REV276.json"),read)));

function validate279(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const paths=["spec/review/TECHNICAL-EVIDENCE-REV276.json","spec/review/TECHNICAL-EVIDENCE-REV277-PENDING.json","spec/review/TECHNICAL-EVIDENCE-REV278-LOCAL.json","spec/review/DECISIONS.json","spec/MODULE-PORTS.json","spec/review/P0-ACTIVE-SCOPE-2026-12-27.json",".github/workflows/deadline-binding.yml","tools/test_deadline_stateful.cpp"];
 const prev=JSON.parse(read(paths[0]).content),local=JSON.parse(read(paths[2]).content),formal=JSON.parse(read(paths[3]).content),port=JSON.parse(read(paths[4]).content).bindings[51],scope=JSON.parse(read(paths[5]).content);
 req(eq(Object.keys(v.source_blobs),[...paths,...Object.keys(local.compiled_source_blobs)]),"Rev279 pin inventory");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev279 source pin "+p);
 for(const [p,s] of Object.entries(local.compiled_source_blobs))req(v.source_blobs[p]===s,"Rev279 exact candidate source "+p);
 req(v.schema_version===1&&v.revision===279&&v.scope==="SAME_AGENT_HOST_ONLY_DEADLINE_BINDING_CI"&&v.tested_commit==="78637dde9ef13201f9e14621ec8e9b9e1332d68e"&&v.previous_ledger.path===paths[0]&&v.previous_ledger.blob_sha===read(paths[0]).sha,"Rev279 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev279 scope");
 req(port.id==="deadline_health"&&port.provider==="thm_platform"&&eq(port.consumers,["thm_safety"]),"Rev279 declared port");
 const b=v.binding;
 req(b.id==="BIND-52"&&b.port===port.id&&b.provider===port.provider&&eq(b.consumers,port.consumers)&&b.disposition==="PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"&&b.runtime_binding_verified===false&&b.independent_acceptance===false&&b.product_acceptance===false,"Rev279 binding");
 req(eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-52"))&&eq(v.port_gap_rows,local.local_or_ci_port_gap_rows),"Rev279 conserved gaps");
 req(v.ci.run_id===52011864630&&eq(v.ci.jobs,[{id:160815881579,profile:"OFF",binding_checks:40,stateful_checks:11,conclusion:"success",checkout_verified:true},{id:160815881289,profile:"ON",binding_checks:40,stateful_checks:11,conclusion:"success",checkout_verified:true}])&&v.ci.compile_time_checks_per_profile===2&&v.ci.warning_and_sanitizer_error_markers===0,"Rev279 CI identity");
 req(eq(v.ci.prior_success,{commit:"f4eb2905c4607566bc06818243baa84c434fa938",run_id:52009121435,jobs:[160807079259,160807078912],checks_per_profile:40}),"Rev279 prior CI");
 const reg=v.ci.intermediate_regressions;
 req(reg.commit==="0587de6b9f619d70578317999774517427526118"&&eq(reg.runs.map(x=>x.id),[52009117759,52009117763,52009117775,52009117783,52009117790,52009117793,52009117799,52009117803,52009117820,52009117831,52009117849,52009117852,52009117898])&&reg.runs.every(x=>x.status==="completed"&&x.conclusion===(x.id===52009117898?"failure":"success")),"Rev279 intermediate failure retained");
 req(eq(v.active_scope_counts,scope.counts)&&scope.counts.active_p0_work_items===4&&scope.counts.unverified_physical_acceptance_gates===5,"Rev279 active scope");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};
 req(eq(v.counts,counts),"Rev279 counts");return counts;
}
function selftest279(v,read){
 const counts=validate279(v,read),cases=[x=>x.source_blobs["tools/test_deadline_binding.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.binding.id="BIND-53",x=>x.binding.runtime_binding_verified=true,x=>x.binding.independent_acceptance=true,x=>x.binding.product_acceptance=true,x=>x.port_gap_rows.pop(),x=>x.ci.jobs.pop(),x=>x.ci.jobs[0].stateful_checks=12,x=>x.ci.jobs[1].conclusion="failure",x=>x.ci.prior_success.run_id=1,x=>x.ci.intermediate_regressions.runs.pop(),x=>x.ci.intermediate_regressions.runs.find(y=>y.id===52009117898).conclusion="success",x=>x.active_scope_counts.unverified_physical_acceptance_gates=4,x=>x.counts.formal_independent_pending=248,x=>x.physical_operation_authorized=true];
 let n=0;for(const mutate of cases){const x=JSON.parse(JSON.stringify(v));mutate(x);let rejected=false;try{validate279(x,read)}catch{rejected=true}if(!rejected)throw Error("Rev279 accepted invalid case "+n);++n;}return {...counts,negative_cases_rejected:n};
}
console.log("THERMION_DEADLINE_LEDGER "+JSON.stringify(selftest279(j("spec/review/TECHNICAL-EVIDENCE-REV279.json"),read)));

function validate281(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV280-PENDING.json",pending=JSON.parse(read(pp).content),prev=JSON.parse(read("spec/review/TECHNICAL-EVIDENCE-REV279.json").content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),port=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings[52];
 req(eq(v.source_blobs,{...pending.source_blobs,[pp]:read(pp).sha}),"Rev281 pin inventory");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev281 source pin "+p);
 req(v.schema_version===1&&v.revision===281&&v.scope==="SAME_AGENT_HOST_ONLY_PASSIVE_RUNTIME_HEALTH_BINDING"&&v.tested_commit==="9547c1aef79005deeb3325ab8bab9c686b8375e7"&&v.tested_commit===pending.candidate_commit&&eq(v.previous_ledger,pending.previous_verified_ledger),"Rev281 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev281 acceptance scope");
 req(port.id==="runtime_health"&&port.provider==="thm_runtime"&&eq(port.consumers,["thm_diagnostics"]),"Rev281 declared binding");
 req(eq(v.binding,{...pending.binding,disposition:"PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"})&&v.binding.id==="BIND-53"&&v.binding.runtime_binding_verified===false&&v.binding.independent_acceptance===false&&v.binding.product_acceptance===false,"Rev281 binding scope");
 req(prev.port_gap_rows.filter(x=>x.id==="BIND-53").length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-53"))&&v.port_gap_rows.some(x=>x.id==="BIND-54"),"Rev281 gaps");
 req(v.ci.run_id===52012212070&&eq(v.ci.jobs,[{id:160816984894,profile:"OFF",checks:32,conclusion:"success",checkout_verified:true},{id:160816985215,profile:"ON",checks:32,conclusion:"success",checkout_verified:true}])&&v.ci.compile_time_checks_per_profile===4&&v.ci.warning_and_sanitizer_error_markers===0&&eq(v.ci.previous_docs_regressions,[52012364351,52012364385,52012364377]),"Rev281 CI");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};
 req(eq(v.counts,counts),"Rev281 counts");return counts;
}
function selftest281(v,read){
 const counts=validate281(v,read),cases=[x=>x.source_blobs["tools/test_runtime_health_binding.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.binding.id="BIND-54",x=>x.binding.runtime_binding_verified=true,x=>x.binding.product_acceptance=true,x=>x.binding.independent_acceptance=true,x=>x.port_gap_rows.pop(),x=>x.port_gap_rows=x.port_gap_rows.filter(y=>y.id!=="BIND-54"),x=>x.ci.jobs.pop(),x=>x.ci.jobs[0].checks=33,x=>x.ci.jobs[1].conclusion="failure",x=>x.ci.compile_time_checks_per_profile=3,x=>x.ci.previous_docs_regressions.pop(),x=>x.counts.formal_independent_pending=248,x=>x.counts.bindings_without_partial_fixture_assertion=36,x=>x.physical_operation_authorized=true];
 let n=0;for(const mutate of cases){const x=JSON.parse(JSON.stringify(v));mutate(x);let rejected=false;try{validate281(x,read)}catch{rejected=true}if(!rejected)throw Error("Rev281 accepted invalid case "+n);++n;}return {...counts,negative_cases_rejected:n};
}
console.log("THERMION_RUNTIME_HEALTH_LEDGER "+JSON.stringify(selftest281(j("spec/review/TECHNICAL-EVIDENCE-REV281.json"),read)));

function validate283(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV282-PENDING.json",lp="spec/review/TECHNICAL-EVIDENCE-REV281.json",pending=JSON.parse(read(pp).content),prev=JSON.parse(read(lp).content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),port=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings[53];
 req(eq(v.source_blobs,{...pending.source_blobs,[pp]:read(pp).sha,[lp]:read(lp).sha}),"Rev283 pin inventory");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev283 source pin "+p);
 req(v.schema_version===1&&v.revision===283&&v.scope==="SAME_AGENT_HOST_ONLY_PASSIVE_SENSOR_HEALTH_BINDING"&&v.tested_commit==="5cc7f806ffb6113917e91acbf497d34261e89692"&&v.tested_commit===pending.candidate_commit&&eq(v.previous_ledger,pending.previous_verified_ledger)&&v.previous_ledger.blob_sha===read(lp).sha,"Rev283 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev283 scope");
 req(port.id==="sensor_health"&&port.provider==="thm_sensor"&&eq(port.consumers,["thm_diagnostics"]),"Rev283 port");
 req(eq(v.binding,{...pending.binding,disposition:"PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"})&&v.binding.id==="BIND-54"&&v.binding.runtime_binding_verified===false&&v.binding.independent_acceptance===false&&v.binding.product_acceptance===false,"Rev283 binding");
 req(prev.port_gap_rows.filter(x=>x.id==="BIND-54").length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-54"))&&v.port_gap_rows.some(x=>x.id==="BIND-55"),"Rev283 gaps");
 req(v.ci.run_id===52012620510&&eq(v.ci.jobs,[{id:160818306165,profile:"OFF",checks:27,conclusion:"success",checkout_verified:true},{id:160818305811,profile:"ON",checks:27,conclusion:"success",checkout_verified:true}])&&v.ci.warning_and_sanitizer_error_markers===0&&eq(v.ci.previous_guard,{run_id:52012728208,job_id:160818640905,negative_cases_rejected:16,conclusion:"success"})&&v.ci.previous_docs_run===52012728186,"Rev283 CI");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};
 req(eq(v.counts,counts),"Rev283 counts");return counts;
}
function selftest283(v,read){
 const counts=validate283(v,read),cases=[x=>x.source_blobs["tools/test_sensor_health_binding.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.binding.id="BIND-55",x=>x.binding.runtime_binding_verified=true,x=>x.binding.product_acceptance=true,x=>x.binding.independent_acceptance=true,x=>x.port_gap_rows.pop(),x=>x.port_gap_rows=x.port_gap_rows.filter(y=>y.id!=="BIND-55"),x=>x.ci.jobs.pop(),x=>x.ci.jobs[0].checks=28,x=>x.ci.jobs[1].conclusion="failure",x=>x.ci.previous_guard.negative_cases_rejected=15,x=>x.ci.previous_docs_run=1,x=>x.counts.formal_independent_pending=248,x=>x.counts.bindings_without_partial_fixture_assertion=35,x=>x.physical_operation_authorized=true];
 let n=0;for(const mutate of cases){const x=JSON.parse(JSON.stringify(v));mutate(x);let rejected=false;try{validate283(x,read)}catch{rejected=true}if(!rejected)throw Error("Rev283 accepted invalid case "+n);++n;}return {...counts,negative_cases_rejected:n};
}
console.log("THERMION_SENSOR_HEALTH_LEDGER "+JSON.stringify(selftest283(j("spec/review/TECHNICAL-EVIDENCE-REV283.json"),read)));

function validate285(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV284-PENDING.json",lp="spec/review/TECHNICAL-EVIDENCE-REV283.json",pending=JSON.parse(read(pp).content),prev=JSON.parse(read(lp).content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),port=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings[54];
 req(eq(v.source_blobs,{...pending.source_blobs,[pp]:read(pp).sha,[lp]:read(lp).sha}),"Rev285 pins");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev285 source "+p);
 req(v.schema_version===1&&v.revision===285&&v.scope==="SAME_AGENT_HOST_ONLY_PASSIVE_MODE_STATUS_BINDING"&&v.tested_commit==="aa4be5ef56c70ccd74e2f8966c6fb94703fbfca4"&&v.tested_commit===pending.candidate_commit&&eq(v.previous_ledger,pending.previous_verified_ledger)&&v.previous_ledger.blob_sha===read(lp).sha,"Rev285 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev285 scope");
 req(port.id==="mode_status"&&port.provider==="thm_modes"&&eq(port.consumers,["thm_diagnostics"]),"Rev285 port");
 req(eq(v.binding,{...pending.binding,disposition:"PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"})&&v.binding.id==="BIND-55"&&v.binding.runtime_binding_verified===false&&v.binding.independent_acceptance===false&&v.binding.product_acceptance===false,"Rev285 binding");
 req(prev.port_gap_rows.filter(x=>x.id==="BIND-55").length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-55"))&&v.port_gap_rows.some(x=>x.id==="BIND-42"),"Rev285 gaps");
 req(v.ci.run_id===52013046407&&eq(v.ci.jobs,[{id:160819654692,profile:"OFF",checks:29,conclusion:"success",checkout_verified:true},{id:160819654397,profile:"ON",checks:29,conclusion:"success",checkout_verified:true}])&&v.ci.compile_time_checks_per_profile===4&&v.ci.warning_and_sanitizer_error_markers===0&&eq(v.ci.previous_guard,{run_id:52013189389,job_id:160820108987,negative_cases_rejected:16,conclusion:"success"})&&v.ci.previous_docs_run===52013189296,"Rev285 CI");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};req(eq(v.counts,counts),"Rev285 counts");return counts;
}
function validate286(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV286-PENDING.json",cp="spec/review/TECHNICAL-EVIDENCE-REV286-CI.json",lp="spec/review/TECHNICAL-EVIDENCE-REV285.json",pending=JSON.parse(read(pp).content),ci=JSON.parse(read(cp).content),prev=JSON.parse(read(lp).content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),port=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings[41];
 req(eq(v.source_blobs,{...pending.source_blobs,[pp]:read(pp).sha,[cp]:read(cp).sha,[lp]:read(lp).sha}),"Rev286 pins");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev286 source "+p);
 req(v.schema_version===1&&v.revision===286&&v.scope==="SAME_AGENT_HOST_ONLY_DENIAL_ONLY_GATE_CONFIG_BINDING"&&v.tested_commit==="02a876cd584773ec239d103cac556d80d8771009"&&v.tested_commit===pending.candidate_commit&&v.tested_commit===ci.tested_commit&&ci.pending_receipt.blob_sha===read(pp).sha&&eq(v.previous_ledger,{path:lp,blob_sha:read(lp).sha}),"Rev286 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev286 scope");
 req(port.id==="gate_config"&&port.provider==="thm_config"&&eq(port.consumers,["thm_output_gate"]),"Rev286 port");
 req(eq(v.binding,{...pending.binding,disposition:"PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"})&&v.binding.id==="BIND-42"&&v.binding.runtime_binding_verified===false&&v.binding.independent_acceptance===false&&v.binding.product_acceptance===false,"Rev286 binding");
 req(prev.port_gap_rows.filter(x=>x.id==="BIND-42").length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-42"))&&!v.port_gap_rows.some(x=>x.id==="BIND-55")&&v.port_gap_rows.some(x=>x.id==="BIND-13"),"Rev286 gaps");
 req(eq(v.ci,ci.ci)&&v.ci.run_id===52013510977&&eq(v.ci.jobs,[{id:160821139586,profile:"OFF",checks:27,conclusion:"success",checkout_verified:true},{id:160821139827,profile:"ON",checks:27,conclusion:"success",checkout_verified:true}])&&v.ci.compile_time_checks_per_profile===4&&v.ci.warning_and_sanitizer_error_markers===0,"Rev286 CI");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};req(eq(v.counts,counts),"Rev286 counts");return counts;
}
function selftest285286(v,read,validate,source,other){
 const counts=validate(v,read),cases=[x=>x.source_blobs[source]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.binding.id=other,x=>x.binding.runtime_binding_verified=true,x=>x.binding.product_acceptance=true,x=>x.binding.independent_acceptance=true,x=>x.port_gap_rows.pop(),x=>x.port_gap_rows=x.port_gap_rows.filter(y=>y.id!==other),x=>x.ci.jobs.pop(),x=>x.ci.jobs[0].checks++,x=>x.ci.jobs[1].conclusion="failure",x=>x.ci.compile_time_checks_per_profile++,x=>x.previous_ledger.blob_sha="0".repeat(40),x=>x.counts.formal_independent_pending=248,x=>x.counts.bindings_without_partial_fixture_assertion--,x=>x.physical_operation_authorized=true];
 let n=0;for(const mutate of cases){const x=JSON.parse(JSON.stringify(v));mutate(x);if(JSON.stringify(x)===JSON.stringify(v))throw Error("Rev"+v.revision+" negative case did not mutate "+n);let rejected=false;try{validate(x,read)}catch{rejected=true}if(!rejected)throw Error("Rev"+v.revision+" accepted invalid case "+n);++n;}return {...counts,negative_cases_rejected:n};
}
console.log("THERMION_MODE_STATUS_LEDGER "+JSON.stringify(selftest285286(j("spec/review/TECHNICAL-EVIDENCE-REV285.json"),read,validate285,"tools/test_mode_status_binding.cpp","BIND-42")));
console.log("THERMION_GATE_CONFIG_LEDGER "+JSON.stringify(selftest285286(j("spec/review/TECHNICAL-EVIDENCE-REV286.json"),read,validate286,"tools/test_gate_config_binding.cpp","BIND-13")));

function validate288(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV287-PENDING.json",cp="spec/review/TECHNICAL-EVIDENCE-REV287-CI.json",lp="spec/review/TECHNICAL-EVIDENCE-REV286.json",pending=JSON.parse(read(pp).content),ci=JSON.parse(read(cp).content),prev=JSON.parse(read(lp).content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),port=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings[12];
 req(eq(v.source_blobs,{...pending.source_blobs,[pp]:read(pp).sha,[cp]:read(cp).sha,[lp]:read(lp).sha}),"Rev288 pins");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev288 source "+p);
 req(v.schema_version===1&&v.revision===288&&v.scope==="SAME_AGENT_HOST_ONLY_DENIAL_ONLY_RUNTIME_OUTPUT_REQUEST"&&v.tested_commit==="b36926a9bbf121c6129c86133fcbdd4f15d72e8e"&&v.tested_commit===pending.candidate_commit&&v.tested_commit===ci.tested_commit&&ci.pending_receipt.blob_sha===read(pp).sha&&eq(v.previous_ledger,{path:lp,blob_sha:read(lp).sha}),"Rev288 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev288 scope");
 req(port.id==="output_request"&&port.provider==="thm_output_gate"&&eq(port.consumers,["thm_runtime"]),"Rev288 port");
 req(eq(v.binding,{...pending.binding,disposition:"PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"})&&v.binding.id==="BIND-13"&&v.binding.runtime_binding_verified===false&&v.binding.independent_acceptance===false&&v.binding.product_acceptance===false,"Rev288 binding");
 req(prev.port_gap_rows.filter(x=>x.id==="BIND-13").length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-13"))&&v.port_gap_rows.some(x=>x.id==="BIND-15"),"Rev288 gaps");
 req(v.ci.run_id===52014052098&&eq(v.ci.jobs,[{id:160822858312,profile:"OFF",checks:27,conclusion:"success",checkout_verified:true},{id:160822857962,profile:"ON",checks:27,conclusion:"success",checkout_verified:true}])&&v.ci.compile_time_checks_per_profile===3&&v.ci.warning_and_sanitizer_error_markers===0&&eq(v.ci,{...ci.ci,previous_guards:{run_id:52014259569,job_id:160823527411,rev285_negative_cases_rejected:16,rev286_negative_cases_rejected:16,conclusion:"success"},previous_docs_run:52014259540}),"Rev288 CI");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};req(eq(v.counts,counts),"Rev288 counts");return counts;
}
console.log("THERMION_OUTPUT_REQUEST_LEDGER "+JSON.stringify(selftest285286(j("spec/review/TECHNICAL-EVIDENCE-REV288.json"),read,validate288,"tools/test_output_request_binding.cpp","BIND-15")));

function validate290(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV289-PENDING.json",cp="spec/review/TECHNICAL-EVIDENCE-REV289-CI.json",lp="spec/review/TECHNICAL-EVIDENCE-REV288.json",pending=JSON.parse(read(pp).content),ci=JSON.parse(read(cp).content),prev=JSON.parse(read(lp).content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),port=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings[14];
 req(eq(v.source_blobs,{...pending.source_blobs,[pp]:read(pp).sha,[cp]:read(cp).sha,[lp]:read(lp).sha}),"Rev290 pins");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev290 source "+p);
 req(v.schema_version===1&&v.revision===290&&v.scope==="SAME_AGENT_HOST_ONLY_HISTORICAL_OUTPUT_STATUS_WITNESS"&&v.tested_commit==="50d645800240f3e06fe42b603c98d152fe84f871"&&v.tested_commit===pending.candidate_commit&&v.tested_commit===ci.tested_commit&&ci.pending_receipt.blob_sha===read(pp).sha&&eq(v.previous_ledger,{path:lp,blob_sha:read(lp).sha}),"Rev290 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev290 scope");
 req(port.id==="output_status"&&port.provider==="thm_output_gate"&&eq(port.consumers,["thm_safety","thm_runtime","thm_diagnostics"]),"Rev290 port");
 req(eq(v.binding,{...pending.binding,disposition:"PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"})&&v.binding.id==="BIND-15"&&v.binding.runtime_binding_verified===false&&v.binding.independent_acceptance===false&&v.binding.product_acceptance===false,"Rev290 binding");
 req(prev.port_gap_rows.filter(x=>x.id==="BIND-15").length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-15"))&&v.port_gap_rows.some(x=>x.id==="BIND-41"),"Rev290 gaps");
 req(v.ci.run_id===52014690091&&eq(v.ci.jobs,[{id:160824916231,profile:"OFF",checks:28,conclusion:"success",checkout_verified:true},{id:160824916515,profile:"ON",checks:28,conclusion:"success",checkout_verified:true}])&&v.ci.compile_time_checks_per_profile===4&&v.ci.warning_and_sanitizer_error_markers===0&&eq(v.ci,{...ci.ci,previous_guard_correction:{...ci.guard_correction,corrected_job:160826660091,negative_cases_rejected:16,conclusion:"success"},corrected_docs_job:160826661150,corrected_docs_conclusion:"success"})&&ci.guard_correction.failed_run===52014762406&&ci.guard_correction.fix_commit==="15192cdba11790f5bde3c74a3602b1fc01be4f3f"&&ci.guard_correction.development_run===52015245222&&ci.guard_correction.docs_run===52015245193,"Rev290 CI");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};req(eq(v.counts,counts),"Rev290 counts");return counts;
}
function validate292(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV291-PENDING.json",lp="spec/review/TECHNICAL-EVIDENCE-REV290.json",pending=JSON.parse(read(pp).content),prev=JSON.parse(read(lp).content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),port=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings[40];
 const extra={"firmware/host/components/thm_contracts/include/thm/contracts.hpp":"972686f49df569b29861546d998072719f739b7c","firmware/host/components/thm_contracts/include/thm/gate_contracts.hpp":"18de7577502922c4049e6b5ef30c6025564e7bbe","firmware/host/components/thm_contracts/include/thm/safety_contracts.hpp":"6165db58f339e2162b2bd1dd05ba56f448a98276","firmware/host/components/thm_contracts/include/thm/mode_contracts.hpp":"c236767bc3a10bc9fec3081927b6cb9ff41e2954"};
 req(eq(v.source_blobs,{...pending.source_blobs,...extra,[pp]:read(pp).sha,[lp]:read(lp).sha}),"Rev292 pins");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev292 source "+p);
 req(v.schema_version===1&&v.revision===292&&v.scope==="SAME_AGENT_HOST_ONLY_LIVE_SENSOR_POLICY_SAMPLE"&&v.tested_commit==="cc22fe736512ed36afc37dd1afa3d67bf5feadfa"&&v.tested_commit===pending.candidate_commit&&eq(v.previous_ledger,{path:lp,blob_sha:read(lp).sha}),"Rev292 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev292 scope");
 req(port.id==="policy_sample"&&port.provider==="thm_sensor"&&eq(port.consumers,["thm_heater","thm_fan"]),"Rev292 port");
 req(eq(v.binding,{...pending.binding,disposition:"PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"})&&v.binding.id==="BIND-41"&&v.binding.runtime_binding_verified===false&&v.binding.independent_acceptance===false&&v.binding.product_acceptance===false,"Rev292 binding");
 req(prev.port_gap_rows.filter(x=>x.id==="BIND-41").length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-41"))&&!v.port_gap_rows.some(x=>x.id==="BIND-15")&&v.port_gap_rows.some(x=>x.id==="BIND-51"),"Rev292 gaps");
 req(v.ci.run_id===52015091514&&eq(v.ci.jobs,[{id:160826170905,profile:"OFF",checks:26,conclusion:"success",checkout_verified:true},{id:160826170631,profile:"ON",checks:26,conclusion:"success",checkout_verified:true}])&&v.ci.compile_time_checks_per_profile===3&&v.ci.warning_and_sanitizer_error_markers===0,"Rev292 CI");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};req(eq(v.counts,counts),"Rev292 counts");return counts;
}
console.log("THERMION_OUTPUT_STATUS_LEDGER "+JSON.stringify(selftest285286(j("spec/review/TECHNICAL-EVIDENCE-REV290.json"),read,validate290,"tools/test_output_status_binding.cpp","BIND-41")));
console.log("THERMION_POLICY_SAMPLE_LEDGER "+JSON.stringify(selftest285286(j("spec/review/TECHNICAL-EVIDENCE-REV292.json"),read,validate292,"tools/test_policy_sample_binding.cpp","BIND-51")));

function validate295(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV294-PENDING.json",lp="spec/review/TECHNICAL-EVIDENCE-REV292.json",pending=JSON.parse(read(pp).content),prev=JSON.parse(read(lp).content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),port=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings[50];
 req(eq(v.source_blobs,{...pending.source_blobs,[pp]:read(pp).sha,[lp]:read(lp).sha}),"Rev295 pins");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev295 source "+p);
 req(v.schema_version===1&&v.revision===295&&v.scope==="SAME_AGENT_HOST_ONLY_EXPLICIT_FAULT_ACKNOWLEDGEMENT_REQUEST"&&v.tested_commit==="ca56734ecb32263d7fe2f3d9554ea619d5050c21"&&v.tested_commit===pending.candidate_commit&&eq(v.previous_ledger,pending.previous_verified_ledger)&&v.previous_ledger.blob_sha===read(lp).sha,"Rev295 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev295 scope");
 req(port.id==="fault_reset_request"&&port.provider==="thm_safety"&&eq(port.consumers,["thm_modes"]),"Rev295 port");
 req(eq(v.binding,{...pending.binding,disposition:"PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"})&&v.binding.id==="BIND-51"&&v.binding.runtime_binding_verified===false&&v.binding.independent_acceptance===false&&v.binding.product_acceptance===false,"Rev295 binding");
 req(prev.port_gap_rows.filter(x=>x.id==="BIND-51").length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-51"))&&v.port_gap_rows.some(x=>x.id==="BIND-06"),"Rev295 gaps");
 req(v.ci.run_id===52016819080&&eq(v.ci.jobs,[{id:160831691816,profile:"OFF",checks:33,conclusion:"success",checkout_verified:true},{id:160831692086,profile:"ON",checks:33,conclusion:"success",checkout_verified:true}])&&v.ci.compile_time_checks_per_profile===3&&v.ci.warning_and_sanitizer_error_markers===0&&eq(v.ci.superseded_candidate,{...pending.ci.superseded_candidate,checks_per_profile:32,conclusion:"success",jobs:[160831398688,160831398381]})&&v.ci.superseded_candidate.run_id===52016727544,"Rev295 CI");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};req(eq(v.counts,counts),"Rev295 counts");return counts;
}
function validate297(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV296-PENDING.json",localp="spec/review/TECHNICAL-EVIDENCE-REV296-LOCAL.json",lp="spec/review/TECHNICAL-EVIDENCE-REV295.json",pending=JSON.parse(read(pp).content),local=JSON.parse(read(localp).content),prev=JSON.parse(read(lp).content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),port=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings[5];
 req(eq(v.source_blobs,{...pending.source_blobs,[pp]:read(pp).sha,[localp]:read(localp).sha,[lp]:read(lp).sha}),"Rev297 pins");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev297 source "+p);
 req(v.schema_version===1&&v.revision===297&&v.scope==="SAME_AGENT_HOST_ONLY_DENIAL_ONLY_REGULATION_REQUEST"&&v.tested_commit==="85ba8c148d7fcda3f92048bea930298055a1efe0"&&v.tested_commit===pending.candidate_commit&&v.tested_commit===local.tested_commit&&local.pending_receipt.blob_sha===read(pp).sha&&eq(v.previous_ledger,{path:lp,blob_sha:read(lp).sha}),"Rev297 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev297 scope");
 req(port.id==="regulation_request"&&port.provider==="thm_regulation"&&eq(port.consumers,["thm_runtime"]),"Rev297 port");
 req(eq(v.binding,{...pending.binding,disposition:"PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"})&&v.binding.id==="BIND-06"&&v.binding.runtime_binding_verified===false&&v.binding.independent_acceptance===false&&v.binding.product_acceptance===false,"Rev297 binding");
 req(prev.port_gap_rows.filter(x=>x.id==="BIND-06").length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-06"))&&!v.port_gap_rows.some(x=>x.id==="BIND-51")&&v.port_gap_rows.some(x=>x.id==="BIND-07"),"Rev297 gaps");
 req(v.ci.run_id===52017347297&&eq(v.ci.jobs,[{id:160833367158,profile:"OFF",checks:38,conclusion:"success",checkout_verified:true},{id:160833366761,profile:"ON",checks:38,conclusion:"success",checkout_verified:true}])&&v.ci.compile_time_checks_per_profile===3&&v.ci.warning_and_sanitizer_error_markers===0,"Rev297 CI");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};req(eq(v.counts,counts),"Rev297 counts");return counts;
}
console.log("THERMION_FAULT_RESET_LEDGER "+JSON.stringify(selftest285286(j("spec/review/TECHNICAL-EVIDENCE-REV295.json"),read,validate295,"tools/test_fault_reset_binding.cpp","BIND-06")));
console.log("THERMION_REGULATION_REQUEST_LEDGER "+JSON.stringify(selftest285286(j("spec/review/TECHNICAL-EVIDENCE-REV297.json"),read,validate297,"tools/test_regulation_request_binding.cpp","BIND-07")));

function validate299(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV298-PENDING.json",lp="spec/review/TECHNICAL-EVIDENCE-REV297.json",pending=JSON.parse(read(pp).content),prev=JSON.parse(read(lp).content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),port=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings[6];
 req(eq(v.source_blobs,{...pending.source_blobs,[pp]:read(pp).sha,[lp]:read(lp).sha}),"Rev299 pins");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev299 source "+p);
 req(v.schema_version===1&&v.revision===299&&v.scope==="SAME_AGENT_HOST_ONLY_DENIAL_ONLY_HEATER_REQUEST"&&v.tested_commit==="506c6dfe032d18cdb59d00a4dd45b50a58d7fc1d"&&v.tested_commit===pending.candidate_commit&&eq(v.previous_ledger,pending.previous_verified_ledger)&&v.previous_ledger.blob_sha===read(lp).sha,"Rev299 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev299 scope");
 req(port.id==="heater_request"&&port.provider==="thm_heater"&&eq(port.consumers,["thm_runtime"]),"Rev299 port");
 req(eq(v.binding,{...pending.binding,disposition:"PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"})&&v.binding.id==="BIND-07"&&v.binding.runtime_binding_verified===false&&v.binding.independent_acceptance===false&&v.binding.product_acceptance===false,"Rev299 binding");
 req(prev.port_gap_rows.filter(x=>x.id==="BIND-07").length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-07"))&&v.port_gap_rows.some(x=>x.id==="BIND-08"),"Rev299 gaps");
 req(v.ci.run_id===52018297859&&eq(v.ci.jobs,[{id:160836458421,profile:"OFF",checks:28,conclusion:"success",checkout_verified:true},{id:160836458173,profile:"ON",checks:28,conclusion:"success",checkout_verified:true}])&&v.ci.compile_time_checks_per_profile===3&&v.ci.warning_and_sanitizer_error_markers===0&&eq(v.ci.previous_final_regressions,[52018523323,52018523330,52018523339]),"Rev299 CI");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};req(eq(v.counts,counts),"Rev299 counts");return counts;
}
console.log("THERMION_HEATER_REQUEST_LEDGER "+JSON.stringify(selftest285286(j("spec/review/TECHNICAL-EVIDENCE-REV299.json"),read,validate299,"tools/test_heater_request_binding.cpp","BIND-08")));

function validate301(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV300-PENDING.json",lp="spec/review/TECHNICAL-EVIDENCE-REV299.json",pending=JSON.parse(read(pp).content),prev=JSON.parse(read(lp).content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),port=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings[7];
 req(eq(v.source_blobs,{...pending.source_blobs,[pp]:read(pp).sha,[lp]:read(lp).sha}),"Rev301 pins");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev301 source "+p);
 req(v.schema_version===1&&v.revision===301&&v.scope==="SAME_AGENT_HOST_ONLY_SEPARATE_DENIAL_ONLY_FAN_REQUEST"&&v.tested_commit==="71dab9f12060c52265863b1a28470f013c5c6552"&&v.tested_commit===pending.candidate_commit&&eq(v.previous_ledger,pending.previous_verified_ledger)&&v.previous_ledger.blob_sha===read(lp).sha,"Rev301 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev301 scope");
 req(port.id==="fan_request"&&port.provider==="thm_fan"&&eq(port.consumers,["thm_runtime"]),"Rev301 port");
 req(eq(v.binding,{...pending.binding,disposition:"PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"})&&v.binding.id==="BIND-08"&&v.binding.runtime_binding_verified===false&&v.binding.independent_acceptance===false&&v.binding.product_acceptance===false,"Rev301 binding");
 req(prev.port_gap_rows.filter(x=>x.id==="BIND-08").length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-08"))&&v.port_gap_rows.some(x=>x.id==="BIND-20"),"Rev301 gaps");
 req(v.ci.run_id===52018936244&&eq(v.ci.jobs,[{id:160838470533,profile:"OFF",checks:36,conclusion:"success",checkout_verified:true},{id:160838470892,profile:"ON",checks:36,conclusion:"success",checkout_verified:true}])&&v.ci.compile_time_checks_per_profile===3&&v.ci.warning_and_sanitizer_error_markers===0&&eq(v.ci.previous_guard,{run_id:52019042548,job_id:160838800349,negative_cases_rejected:16,conclusion:"success"})&&v.ci.previous_docs_run===52019042549,"Rev301 CI");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};req(eq(v.counts,counts),"Rev301 counts");return counts;
}
console.log("THERMION_FAN_REQUEST_LEDGER "+JSON.stringify(selftest285286(j("spec/review/TECHNICAL-EVIDENCE-REV301.json"),read,validate301,"tools/test_fan_request_binding.cpp","BIND-20")));

function validate303(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV302-PENDING.json",lp="spec/review/TECHNICAL-EVIDENCE-REV301.json",pending=JSON.parse(read(pp).content),prev=JSON.parse(read(lp).content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),port=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings[15];
 req(eq(v.source_blobs,{...pending.source_blobs,[pp]:read(pp).sha,[lp]:read(lp).sha}),"Rev303 pins");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev303 source "+p);
 req(v.schema_version===1&&v.revision===303&&v.scope==="SAME_AGENT_HOST_ONLY_PARTIAL_VALIDATED_CONFIG_SAFETY_AND_MODES"&&v.tested_commit==="e3b98ae54610ea11144d0c05473171843dda3f0f"&&v.tested_commit===pending.candidate_commit&&eq(v.previous_ledger,pending.previous_verified_ledger)&&v.previous_ledger.blob_sha===read(lp).sha,"Rev303 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev303 scope");
 req(port.id==="validated_config"&&port.provider==="thm_config"&&eq(port.consumers,["thm_sensor","thm_safety","thm_regulation","thm_heater","thm_fan","thm_modes","thm_runtime"]),"Rev303 port");
 req(eq(v.binding,{...pending.binding,disposition:"PARTIAL_HOST_FIXTURE_ASSERTION_ANCHORED"})&&v.binding.id==="BIND-16"&&eq(v.binding.host_consumers_in_candidate,["thm_safety","thm_modes"])&&v.binding.runtime_binding_verified===false&&v.binding.independent_acceptance===false&&v.binding.product_acceptance===false,"Rev303 binding");
 req(prev.port_gap_rows.filter(x=>x.id==="BIND-16").length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-16"))&&v.port_gap_rows.some(x=>x.id==="BIND-20"),"Rev303 gaps");
 req(v.ci.run_id===52019981825&&eq(v.ci.jobs,[{id:160841845452,profile:"OFF",checks:35,conclusion:"success",checkout_verified:true},{id:160841845603,profile:"ON",checks:35,conclusion:"success",checkout_verified:true}])&&v.ci.compile_time_checks_per_profile===4&&v.ci.warning_and_sanitizer_error_markers===0&&eq(v.ci.superseded_candidate,{...pending.ci.superseded_candidate,checks_per_profile:34,conclusion:"success",jobs:[160841772224,160841771876]})&&eq(v.ci.previous_final_regressions,[52020175173,52020175195,52020175114]),"Rev303 CI");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};req(eq(v.counts,counts),"Rev303 counts");return counts;
}
console.log("THERMION_VALIDATED_CONFIG_LEDGER "+JSON.stringify(selftest285286(j("spec/review/TECHNICAL-EVIDENCE-REV303.json"),read,validate303,"tools/test_validated_config_binding.cpp","BIND-20")));

function validate305(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV304-PENDING.json",lp="spec/review/TECHNICAL-EVIDENCE-REV303.json",pending=JSON.parse(read(pp).content),prev=JSON.parse(read(lp).content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),port=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings[15];
 req(eq(v.source_blobs,{...pending.source_blobs,[pp]:read(pp).sha,[lp]:read(lp).sha})&&Object.keys(pending.source_blobs).length===39,"Rev305 pins");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev305 source "+p);
 req(v.schema_version===1&&v.revision===305&&v.status==="SUPPLEMENTAL_HOST_CONSUMER_EVIDENCE_VERIFIED"&&v.scope===pending.scope&&v.scope==="SAME_AGENT_HOST_ONLY_ADDITIONAL_FIVE_VALIDATED_CONFIG_CONSUMERS"&&v.tested_commit==="5717c521552e346c7e6a89eea533152b3dec1df3"&&v.tested_commit===pending.candidate_commit&&eq(v.primary_ledger,pending.previous_verified_ledger)&&v.primary_ledger.blob_sha===read(lp).sha,"Rev305 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.runtime_binding_verified===false&&v.independent_acceptance===false&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev305 scope");
 req(v.binding_id==="BIND-16"&&port.id==="validated_config"&&eq(v.host_consumers_verified,port.consumers)&&eq(v.primary_host_consumers,prev.binding.host_consumers_in_candidate)&&eq(v.supplemental_host_consumers,pending.additional_host_consumers_in_candidate)&&eq(v.supplemental_host_consumers,["thm_sensor","thm_regulation","thm_heater","thm_fan","thm_runtime"])&&new Set([...v.primary_host_consumers,...v.supplemental_host_consumers]).size===7&&port.consumers.every(x=>[...v.primary_host_consumers,...v.supplemental_host_consumers].includes(x)),"Rev305 consumer coverage");
 req(eq(v.port_gap_rows,prev.port_gap_rows)&&eq(v.counts,prev.counts)&&v.new_binding_anchors===0&&!v.port_gap_rows.some(x=>x.id==="BIND-16"),"Rev305 no double count");
 req(v.ci.run_id===52021040434&&eq(v.ci.jobs,[{id:160845238983,profile:"OFF",checks:41,conclusion:"success",checkout_verified:true},{id:160845238573,profile:"ON",checks:41,conclusion:"success",checkout_verified:true}])&&v.ci.warning_and_sanitizer_error_markers===0&&eq(v.ci.workflow_correction,pending.ci.workflow_correction)&&eq(v.ci.previous_guard,{run_id:52020825358,job_id:160844537459,negative_cases_rejected:16,conclusion:"success"})&&v.ci.previous_docs_run===52020825331&&eq(v.ci.previous_final_regressions,[52021357626,52021357649,52021357625])&&eq(v.source_recheck,{matched:39,total:39}),"Rev305 CI");return v.counts;
}
function validate305Profiles(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const lp="spec/review/TECHNICAL-EVIDENCE-REV305.json",pp="spec/MODULE-PORTS.json",ledger=JSON.parse(read(lp).content),ports=JSON.parse(read(pp).content);
 req(v.schema_version===1&&v.revision===305&&v.scope==="REMAINING_PORT_PROFILE_AUDIT_NOT_ACCEPTANCE"&&eq(v.sources,{[lp]:read(lp).sha,[pp]:read(pp).sha})&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev305 profile identity");
 const rows=ledger.port_gap_rows.map(g=>{const b=ports.bindings[Number(g.id.slice(5))-1];req(b.id===g.port,"Rev305 profile mapping");return {id:g.id,port:b.id,provider:b.provider,consumers:b.consumers,profiles:b.profiles,kind:b.kind,disposition:g.disposition,host_profile_eligible:b.profiles.includes("host_mock"),next_evidence_class:b.profiles.includes("target_mock")?"TARGET_MOCK_UNAVAILABLE_PROVIDER_LINK_AND_NATIVE_NEGATIVE_CHECKS":"PRODUCT_CANDIDATE_ADMISSION_REQUIRED"}});
 req(eq(v.rows,rows)&&rows.length===26&&rows.every(x=>!x.host_profile_eligible)&&rows.filter(x=>x.profiles.includes("target_mock")).length===1&&rows.find(x=>x.profiles.includes("target_mock")).id==="BIND-48","Rev305 profile coverage");
 const counts={remaining_without_partial_fixture_assertion:rows.length,host_mock_eligible:0,target_mock_and_product_candidate:1,product_candidate_only:25,requirements_without_direct_assertion:ledger.counts.remaining_without_direct_assertion,combined_partial_evidence_gaps:rows.length+ledger.counts.remaining_without_direct_assertion,formal_independent_pending:ledger.counts.formal_independent_pending};req(eq(v.counts,counts),"Rev305 profile counts");return counts;
}
function negative305(v,validator,mutators){
 const counts=validator(v,read);let n=0;
 for(const mutate of mutators){const x=JSON.parse(JSON.stringify(v));mutate(x);if(JSON.stringify(x)===JSON.stringify(v))throw Error("Rev305 no-op mutation "+n);let rejected=false;try{validator(x,read)}catch{rejected=true}if(!rejected)throw Error("Rev305 accepted mutation "+n);++n;}return {...counts,negative_cases_rejected:n};
}
console.log("THERMION_VALIDATED_CONFIG_SUPPLEMENT "+JSON.stringify(negative305(j("spec/review/TECHNICAL-EVIDENCE-REV305.json"),validate305,[
 x=>x.source_blobs["tools/test_validated_config_consumers.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.primary_ledger.blob_sha="0".repeat(40),x=>x.binding_id="BIND-20",x=>x.host_consumers_verified.pop(),x=>x.primary_host_consumers[0]="thm_sensor",x=>x.supplemental_host_consumers.pop(),x=>x.new_binding_anchors=1,x=>x.counts.bindings_with_partial_fixture_assertion++,x=>x.port_gap_rows.pop(),x=>x.ci.jobs.pop(),x=>x.ci.jobs[0].checks++,x=>x.ci.jobs[1].conclusion="failure",x=>x.runtime_binding_verified=true,x=>x.independent_acceptance=true,x=>x.physical_operation_authorized=true
])));
console.log("THERMION_REMAINING_PORT_PROFILES "+JSON.stringify(negative305(j("spec/review/REMAINING-PORT-PROFILES-REV305.json"),validate305Profiles,[
 x=>x.rows.pop(),x=>x.rows[0].profiles.push("host_mock"),x=>x.rows[0].host_profile_eligible=true,x=>x.rows.find(y=>y.id==="BIND-48").profiles=["product_candidate"],x=>x.counts.host_mock_eligible++,x=>x.counts.combined_partial_evidence_gaps--,x=>x.rows[0].next_evidence_class="HOST_PASS",x=>x.product_acceptance=true
])));

function validate307(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/TECHNICAL-EVIDENCE-REV306-PENDING.json",lp="spec/review/TECHNICAL-EVIDENCE-REV305.json",ap="spec/review/REMAINING-PORT-PROFILES-REV305.json",pending=JSON.parse(read(pp).content),prev=JSON.parse(read(lp).content),audit=JSON.parse(read(ap).content),formal=JSON.parse(read("spec/review/DECISIONS.json").content),ports=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings,port=ports[47];
 req(eq(v.source_blobs,{...pending.witness_boundary_source_blobs,[pp]:read(pp).sha,[lp]:read(lp).sha,[ap]:read(ap).sha})&&Object.keys(pending.witness_boundary_source_blobs).length===25,"Rev307 pins");
 for(const [p,s] of Object.entries(v.source_blobs))req(read(p).sha===s,"Rev307 source "+p);
 req(v.schema_version===1&&v.revision===307&&v.status==="TARGET_MOCK_NEGATIVE_WITNESS_VERIFIED"&&v.scope===pending.scope&&v.scope==="SAME_AGENT_TARGET_MOCK_UNAVAILABLE_INDICATOR_NEGATIVE_WITNESS"&&v.tested_commit==="ba46b3e68fb6a1aefe22fd309be92cc4ac792ec1"&&v.tested_commit===pending.candidate_commit&&eq(v.previous_ledger,{path:lp,blob_sha:read(lp).sha})&&eq(v.profile_audit,{path:ap,blob_sha:read(ap).sha}),"Rev307 identity");
 req(formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW")&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev307 scope");
 req(port.id==="local_indicator"&&port.provider==="thm_hal"&&eq(port.consumers,["thm_local_ui"])&&eq(port.profiles,["target_mock","product_candidate"])&&eq(v.binding,{...pending.binding,disposition:"PARTIAL_TARGET_MOCK_NEGATIVE_WITNESS_ANCHORED"})&&v.binding.id==="BIND-48"&&v.binding.runtime_binding_verified===false&&v.binding.product_acceptance===false&&v.binding.independent_acceptance===false,"Rev307 binding");
 req(prev.port_gap_rows.filter(x=>x.id==="BIND-48").length===1&&eq(v.port_gap_rows,prev.port_gap_rows.filter(x=>x.id!=="BIND-48"))&&v.port_gap_rows.length===25&&v.port_gap_rows.every(x=>eq(ports[Number(x.id.slice(5))-1].profiles,["product_candidate"]))&&audit.counts.product_candidate_only===25,"Rev307 gaps");
 const c=v.ci,l=c.link;
 req(c.run_id===52022611701&&c.job_id===160850217541&&c.checkout_verified===true&&c.conclusion==="success"&&c.native_checks_per_profile===15&&c.composition_checks_per_profile===23&&c.compile_time_checks===4&&eq(c.profiles,["OFF","ON"])&&c.parser_negative_cases===12&&c.canonical_composition_blob==="48058526dadef4c7143109b6c6b63e7d2e6708aa"&&c.overlay_composition_blob==="8eb3a81a7023af087b624b8d5b9b4e2d0a4a4a3c"&&c.canonical_checkout_unchanged===true&&c.witness_marker_retained===true&&c.sdk_commit==="051e4c4eb20346e043cdd47bc388fde75ff8af63"&&eq(c.previous_final_regressions,[52022829112,52022829127,52022829115])&&eq(v.source_recheck,{matched:25,total:25}),"Rev307 CI");
 req(l.passed===true&&l.scope==="UNAVAILABLE_PROVIDER_LINK_ONLY"&&l.target==="esp32c3"&&l.libc==="Picolibc"&&l.physical_operation_authorized===false&&l.product_link_accepted===false&&l.elf_bytes===3717764&&l.elf_sha256==="d7c40087dd2dccdbb07c8cf04fb418ffd7c802d68e16c02204bbe193d0e2e967"&&l.map_sha256==="c2b0607b31219dc5acbebc272dd062e2606daa5a9c6d5221d8a59d3f87aee873"&&Object.keys(l.first_party).length===18&&Object.values(l.first_party).every(x=>x.effective_standard==="-std=gnu++23"&&/^[a-f0-9]{64}$/.test(x.source_sha256))&&l.first_party["target_mock/main/unavailable_composition.cpp"].source_sha256==="aae6690505c9c707b69844356e9711777de9c6ecb26f4af03e09dac86c28b535","Rev307 link");
 const counts={...prev.counts,new_binding_anchors:1,bindings_with_partial_fixture_assertion:prev.counts.bindings_with_partial_fixture_assertion+1,bindings_without_partial_fixture_assertion:v.port_gap_rows.length};req(eq(v.counts,counts),"Rev307 counts");return counts;
}
console.log("THERMION_TARGET_INDICATOR_LEDGER "+JSON.stringify(negative305(j("spec/review/TECHNICAL-EVIDENCE-REV307.json"),validate307,[
 x=>x.source_blobs["tools/prepare_target_indicator_witness.py"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.binding.disposition="ACCEPTED",x=>x.binding.runtime_binding_verified=true,x=>x.binding.independent_acceptance=true,x=>x.ci.native_checks_per_profile++,x=>x.ci.composition_checks_per_profile++,x=>x.ci.overlay_composition_blob=x.ci.canonical_composition_blob,x=>x.ci.canonical_checkout_unchanged=false,x=>x.ci.witness_marker_retained=false,x=>x.ci.link.product_link_accepted=true,x=>x.ci.link.libc="newlib",x=>x.ci.link.elf_sha256="0".repeat(64),x=>x.port_gap_rows.pop(),x=>x.counts.bindings_with_partial_fixture_assertion++,x=>x.physical_operation_authorized=true
])));

function validate308(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const lp="spec/review/TECHNICAL-EVIDENCE-REV307.json",prev=JSON.parse(read(lp).content),ports=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings,formal=JSON.parse(read("spec/review/DECISIONS.json").content);
 const pins={"tools/offline/transport_session_model.hpp":"79ff7c8a784ff9ece8053608fdc84d3dbf4f32da","tools/test_transport_session_model.cpp":"bfbe45f15767e49e676583cf8d6c3eb0a1726552",".github/workflows/offline-session-model.yml":"473f9be17efefcf3df5f552fd91e8441f530d2fa","spec/neutral/BEHAVIORAL-SPECIFICATION.md":"e8c3fcefbca20278c927d122f50f078696126568","spec/neutral/VERIFICATION-PLAN.md":"cad383dca9dbd3efe839183a370875237688cefd","spec/MODULE-GRAPH.json":"73c1686d66c85cb6f1798b738362685abee5ef8b","spec/MODULE-PORTS.json":"c2a2dfb84359d285d6e76852226c88c73991fd76","DEVELOPMENT-ROLE-POLICY.json":"893c986efcd2541ee25c9d53e5cc3a729f572296","spec/review/P0-ACTIVE-SCOPE-2026-12-27.json":"9f2d36a7bbf01396ba30fe3b1fc435113c1ccf26",[lp]:read(lp).sha};
 req(eq(v.source_blobs,pins),"Rev308 pins");for(const [p,s] of Object.entries(pins))req((p==="DEVELOPMENT-ROLE-POLICY.json"?historicalBlob("d9c40b3c76e32b17752734c90ff5c61b3fb518f5",p):read(p).sha)===s,"Rev308 source "+p);
 req(v.schema_version===1&&v.revision===308&&v.status==="OFFLINE_DESIGN_WITNESS_VERIFIED_NOT_PORT_BINDING"&&v.scope==="SAME_AGENT_OFFLINE_SERIALIZED_TRANSPORT_LIFECYCLE_MODEL"&&v.tested_commit==="d9c40b3c76e32b17752734c90ff5c61b3fb518f5"&&eq(v.previous_verified_ledger,{path:lp,blob_sha:read(lp).sha}),"Rev308 identity");
 req(v.full_product_admission===false&&v.runtime_binding_verified===false&&v.independent_acceptance===false&&v.product_acceptance===false&&v.physical_operation_authorized===false&&formal.decisions.length===249&&formal.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW"),"Rev308 scope");
 req(eq(v.related_open_bindings,["BIND-57","BIND-58","BIND-59"])&&eq(v.related_work_packages,["THM-WP-NET-08","THM-WP-NET-09","THM-WP-NET-12","THM-WP-NET-15"])&&v.related_open_bindings.every(id=>v.port_gap_rows.some(x=>x.id===id)&&eq(ports[Number(id.slice(5))-1].profiles,["product_candidate"]))&&eq(v.port_gap_rows,prev.port_gap_rows)&&eq(v.counts,prev.counts)&&v.new_binding_anchors===0,"Rev308 gaps");
 const c=v.ci;
 req(c.run_id===52023667071&&eq(c.jobs,[{id:160853599374,profile:"OFF",checks:162,conclusion:"success",checkout_verified:true},{id:160853599590,profile:"ON",checks:162,conclusion:"success",checkout_verified:true}])&&c.compile_time_checks_per_profile===2&&c.warning_and_sanitizer_error_markers===0&&c.initial_candidate.commit==="d6e898e474a06de22e9616e05698e046e07886b7"&&c.initial_candidate.run_id===52023634845&&c.initial_candidate.checks_per_profile===144&&c.initial_candidate.conclusion==="success"&&c.intermediate_failure.commit==="1c47acccba3df46727c152621aee26f4e7643923"&&c.intermediate_failure.run_id===52023660118&&c.intermediate_failure.failed_job===160853576430&&c.intermediate_failure.cancelled_job===160853576701&&eq(c.previous_ledger_guard,{run_id:52023427788,job_id:160852848921,negative_cases_rejected:16,conclusion:"success"})&&c.previous_docs_run===52023427814,"Rev308 CI");return v.counts;
}
console.log("THERMION_OFFLINE_SESSION_EVIDENCE "+JSON.stringify(negative305(j("spec/review/TECHNICAL-EVIDENCE-REV308-OFFLINE.json"),validate308,[
 x=>x.source_blobs["tools/offline/transport_session_model.hpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.status="PORT_ACCEPTED",x=>x.related_open_bindings.pop(),x=>x.port_gap_rows.pop(),x=>x.new_binding_anchors=1,x=>x.counts.bindings_with_partial_fixture_assertion++,x=>x.ci.jobs[0].checks++,x=>x.ci.jobs.pop(),x=>x.ci.intermediate_failure.failed_job=0,x=>x.full_product_admission=true,x=>x.runtime_binding_verified=true,x=>x.independent_acceptance=true,x=>x.physical_operation_authorized=true
])));

function validate309(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const lp="spec/review/TECHNICAL-EVIDENCE-REV307.json",pp="spec/review/TECHNICAL-EVIDENCE-REV308-OFFLINE.json",prev=JSON.parse(read(lp).content),prior=JSON.parse(read(pp).content);
 const pins={"tools/offline/bounded_session_payload.hpp":"cf31d6523ee9f2974928241e8a6fb24e90322f08","tools/test_bounded_session_payload.cpp":"170bb050c4585335c532ab67578890aab640e8b2",".github/workflows/offline-bounded-payload.yml":"a8efd78a39f7863d7fc20b35caf2a3a1ced088af","tools/offline/transport_session_model.hpp":"79ff7c8a784ff9ece8053608fdc84d3dbf4f32da","spec/neutral/BEHAVIORAL-SPECIFICATION.md":"e8c3fcefbca20278c927d122f50f078696126568","spec/MODULE-PORTS.json":"c2a2dfb84359d285d6e76852226c88c73991fd76","DEVELOPMENT-ROLE-POLICY.json":"893c986efcd2541ee25c9d53e5cc3a729f572296",[pp]:read(pp).sha,[lp]:read(lp).sha};
 req(eq(v.source_blobs,pins)&&eq(v.source_recheck,{matched:9,total:9}),"Rev309 pins");for(const [p,s] of Object.entries(pins))req((p==="DEVELOPMENT-ROLE-POLICY.json"?historicalBlob("9ef3898db8a23201bc32433cd1f0adb462a8fcf3",p):read(p).sha)===s,"Rev309 source "+p);
 req(v.schema_version===1&&v.revision===309&&v.status==="OFFLINE_BYTE_ASSEMBLY_WITNESS_VERIFIED_NOT_PORT_BINDING"&&v.scope==="SAME_AGENT_OFFLINE_FIXED_CAPACITY_SERIALIZED_PAYLOAD_MODEL"&&v.tested_commit==="9ef3898db8a23201bc32433cd1f0adb462a8fcf3"&&eq(v.previous_verified_ledger,{path:lp,blob_sha:read(lp).sha})&&eq(v.previous_offline_evidence,{path:pp,blob_sha:read(pp).sha}),"Rev309 identity");
 req(v.full_product_admission===false&&v.runtime_binding_verified===false&&v.independent_acceptance===false&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev309 scope");
 req(eq(v.related_open_bindings,prior.related_open_bindings)&&v.related_open_bindings.every(id=>v.port_gap_rows.some(x=>x.id===id))&&eq(v.port_gap_rows,prev.port_gap_rows)&&eq(v.counts,prev.counts)&&v.new_binding_anchors===0,"Rev309 gaps");
 const c=v.ci;req(c.run_id===52024243623&&eq(c.jobs,[{id:160855408119,profile:"OFF",checks:139,conclusion:"success",checkout_verified:true},{id:160855407741,profile:"ON",checks:139,conclusion:"success",checkout_verified:true}])&&c.compile_time_checks_per_profile===2&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52023899355,job_id:160854334496,negative_cases_rejected:14,conclusion:"success"})&&c.previous_docs_run===52023899328&&eq(c.previous_final_regressions,[52023972756,52023972811,52023972764]),"Rev309 CI");return v.counts;
}
console.log("THERMION_OFFLINE_PAYLOAD_EVIDENCE "+JSON.stringify(negative305(j("spec/review/TECHNICAL-EVIDENCE-REV309-OFFLINE.json"),validate309,[
 x=>x.source_blobs["tools/offline/bounded_session_payload.hpp"]="0".repeat(40),x=>x.source_recheck.matched--,x=>x.tested_commit="0".repeat(40),x=>x.previous_offline_evidence.blob_sha="0".repeat(40),x=>x.related_open_bindings.pop(),x=>x.port_gap_rows.pop(),x=>x.new_binding_anchors=1,x=>x.counts.bindings_with_partial_fixture_assertion++,x=>x.ci.jobs[0].checks++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.runtime_binding_verified=true,x=>x.independent_acceptance=true,x=>x.physical_operation_authorized=true
])));

function validate310(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const lp="spec/review/TECHNICAL-EVIDENCE-REV307.json",pp="spec/review/TECHNICAL-EVIDENCE-REV309-OFFLINE.json",prev=JSON.parse(read(lp).content),prior=JSON.parse(read(pp).content);
 const pins={"tools/offline/bounded_json_syntax.hpp":"38ffb490c659233238fc95228809f9fa52ebe586","tools/test_bounded_json_syntax.cpp":"45ee78e90384f5d7789f13c6aa83109d071d801e",".github/workflows/offline-json-syntax.yml":"b858cbd26d2ca8aa949ac4acbd4fa22cf22ebea1","tools/offline/bounded_session_payload.hpp":"cf31d6523ee9f2974928241e8a6fb24e90322f08","tools/offline/transport_session_model.hpp":"79ff7c8a784ff9ece8053608fdc84d3dbf4f32da","spec/neutral/BEHAVIORAL-SPECIFICATION.md":"e8c3fcefbca20278c927d122f50f078696126568","spec/MODULE-PORTS.json":"c2a2dfb84359d285d6e76852226c88c73991fd76",[pp]:read(pp).sha,[lp]:read(lp).sha};
 req(eq(v.source_blobs,pins)&&eq(v.source_recheck,{matched:9,total:9}),"Rev310 pins");for(const [p,s] of Object.entries(pins))req(read(p).sha===s,"Rev310 source "+p);
 req(v.schema_version===1&&v.revision===310&&v.status==="OFFLINE_BOUNDED_JSON_SYNTAX_VERIFIED_NOT_PORT_BINDING"&&v.scope==="SAME_AGENT_OFFLINE_BOUNDED_JSON_UTF8_SYNTAX_MODEL"&&v.tested_commit==="7ea36c076c48f7bb7489fac75cd91ffeacfdad5a"&&eq(v.previous_verified_ledger,{path:lp,blob_sha:read(lp).sha})&&eq(v.previous_offline_evidence,{path:pp,blob_sha:read(pp).sha}),"Rev310 identity");
 req(v.full_product_admission===false&&v.runtime_binding_verified===false&&v.independent_acceptance===false&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev310 scope");
 req(eq(v.related_open_bindings,prior.related_open_bindings)&&v.related_open_bindings.every(id=>v.port_gap_rows.some(x=>x.id===id))&&eq(v.port_gap_rows,prev.port_gap_rows)&&eq(v.counts,prev.counts)&&v.new_binding_anchors===0,"Rev310 gaps");
 const c=v.ci;req(c.run_id===52024785726&&eq(c.jobs,[{id:160857161126,profile:"OFF",checks:375,conclusion:"success",checkout_verified:true},{id:160857160884,profile:"ON",checks:375,conclusion:"success",checkout_verified:true}])&&c.compile_time_checks_per_profile===4&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52024435626,job_id:160856028209,negative_cases_rejected:14,conclusion:"success"})&&c.previous_docs_run===52024435588&&eq(c.previous_final_regressions,[52024473876,52024473957,52024473948]),"Rev310 CI");return v.counts;
}
console.log("THERMION_OFFLINE_JSON_EVIDENCE "+JSON.stringify(negative305(j("spec/review/TECHNICAL-EVIDENCE-REV310-OFFLINE.json"),validate310,[
 x=>x.source_blobs["tools/offline/bounded_json_syntax.hpp"]="0".repeat(40),x=>x.source_recheck.matched--,x=>x.tested_commit="0".repeat(40),x=>x.previous_offline_evidence.blob_sha="0".repeat(40),x=>x.related_open_bindings.pop(),x=>x.port_gap_rows.pop(),x=>x.new_binding_anchors=1,x=>x.counts.bindings_with_partial_fixture_assertion++,x=>x.ci.jobs[0].checks++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.runtime_binding_verified=true,x=>x.independent_acceptance=true,x=>x.physical_operation_authorized=true
])));

function validate311(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const lp="spec/review/TECHNICAL-EVIDENCE-REV307.json",pp="spec/review/TECHNICAL-EVIDENCE-REV310-OFFLINE.json",prev=JSON.parse(read(lp).content),ports=JSON.parse(read("spec/MODULE-PORTS.json").content).bindings;
 const pins={"tools/offline/printer_advisory_model.hpp":"4332b307dc1e115cb55b8fc73471e21a65533267","tools/test_printer_advisory_model.cpp":"aa56ef0b9d9465abb0bc9afc6a3191665ece4d22",".github/workflows/offline-printer-advisory.yml":"f90a1c3459784acd097c1450cca19c9da43e9487","spec/neutral/BEHAVIORAL-SPECIFICATION.md":"e8c3fcefbca20278c927d122f50f078696126568","spec/MODULE-PORTS.json":"c2a2dfb84359d285d6e76852226c88c73991fd76",[pp]:read(pp).sha,[lp]:read(lp).sha};
 req(eq(v.source_blobs,pins)&&eq(v.source_recheck,{matched:7,total:7}),"Rev311 pins");for(const [p,s] of Object.entries(pins))req(read(p).sha===s,"Rev311 source "+p);
 req(v.schema_version===1&&v.revision===311&&v.status==="OFFLINE_TYPED_PRINTER_ADVISORY_VERIFIED_NOT_PORT_BINDING"&&v.scope==="SAME_AGENT_OFFLINE_TYPED_PRINTER_FIELD_FRESHNESS_MODEL"&&v.tested_commit==="e52f4be4b9ad7581cc84f8652daf053d5575342e"&&eq(v.previous_verified_ledger,{path:lp,blob_sha:read(lp).sha})&&eq(v.previous_offline_evidence,{path:pp,blob_sha:read(pp).sha}),"Rev311 identity");
 req(v.full_product_admission===false&&v.runtime_binding_verified===false&&v.independent_acceptance===false&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev311 scope");
 req(eq(v.related_open_bindings,["BIND-32","BIND-33","BIND-34","BIND-35"])&&eq(v.related_requirements,["THM-NR-12-03"])&&v.related_open_bindings.every(id=>v.port_gap_rows.some(x=>x.id===id&&x.port===ports[Number(id.slice(5))-1].id)&&eq(ports[Number(id.slice(5))-1].profiles,["product_candidate"]))&&eq(v.port_gap_rows,prev.port_gap_rows)&&eq(v.counts,prev.counts)&&v.new_binding_anchors===0,"Rev311 gaps");
 const c=v.ci;req(c.run_id===52025655719&&eq(c.jobs,[{id:160859909264,profile:"OFF",checks:160,conclusion:"success",checkout_verified:true},{id:160859909467,profile:"ON",checks:160,conclusion:"success",checkout_verified:true}])&&c.compile_time_checks_per_profile===2&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52024989504,job_id:160857821683,negative_cases_rejected:14,conclusion:"success"})&&c.previous_docs_run===52024989509&&eq(c.previous_final_regressions,[52025032687,52025032647,52025032611]),"Rev311 CI");return v.counts;
}
console.log("THERMION_OFFLINE_PRINTER_ADVISORY_EVIDENCE "+JSON.stringify(negative305(j("spec/review/TECHNICAL-EVIDENCE-REV311-OFFLINE.json"),validate311,[
 x=>x.source_blobs["tools/offline/printer_advisory_model.hpp"]="0".repeat(40),x=>x.source_recheck.matched--,x=>x.tested_commit="0".repeat(40),x=>x.previous_offline_evidence.blob_sha="0".repeat(40),x=>x.related_open_bindings.pop(),x=>x.related_requirements.pop(),x=>x.port_gap_rows.pop(),x=>x.new_binding_anchors=1,x=>x.counts.bindings_with_partial_fixture_assertion++,x=>x.ci.jobs[0].checks++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.runtime_binding_verified=true,x=>x.independent_acceptance=true,x=>x.physical_operation_authorized=true
])));

function validate312(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const lp="spec/review/TECHNICAL-EVIDENCE-REV307.json",pp="spec/review/TECHNICAL-EVIDENCE-REV311-OFFLINE.json",prev=JSON.parse(read(lp).content),prior=JSON.parse(read(pp).content);
 const pins={"tools/offline/printer_advisory_schema.hpp":"4db7564c4427cc8d380fda9501e4892840019ad7","tools/test_printer_advisory_schema.cpp":"72b4eb7e90dc74e76512b94fb5cb9b807c86a700",".github/workflows/offline-printer-schema.yml":"562e12be3cf5fa10e32d7731e36b42c3c2a2e352","tools/offline/printer_advisory_model.hpp":"4332b307dc1e115cb55b8fc73471e21a65533267","tools/offline/bounded_json_syntax.hpp":"38ffb490c659233238fc95228809f9fa52ebe586","spec/neutral/BEHAVIORAL-SPECIFICATION.md":"e8c3fcefbca20278c927d122f50f078696126568","spec/MODULE-PORTS.json":"c2a2dfb84359d285d6e76852226c88c73991fd76",[pp]:read(pp).sha,[lp]:read(lp).sha};
 req(eq(v.source_blobs,pins)&&eq(v.source_recheck,{matched:9,total:9}),"Rev312 pins");for(const [p,s] of Object.entries(pins))req(read(p).sha===s,"Rev312 source "+p);
 req(v.schema_version===1&&v.revision===312&&v.status==="OFFLINE_CLOSED_PRINTER_SCHEMA_VERIFIED_NOT_PORT_BINDING"&&v.scope==="SAME_AGENT_OFFLINE_SYNTHETIC_PRINTER_SCHEMA_DECODER"&&v.tested_commit==="5f2b2e71a1163b02e3035d8cde80dab37fab57ba"&&eq(v.previous_verified_ledger,{path:lp,blob_sha:read(lp).sha})&&eq(v.previous_offline_evidence,{path:pp,blob_sha:read(pp).sha}),"Rev312 identity");
 req(v.full_product_admission===false&&v.runtime_binding_verified===false&&v.independent_acceptance===false&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev312 scope");
 req(eq(v.related_open_bindings,prior.related_open_bindings)&&v.related_open_bindings.every(id=>v.port_gap_rows.some(x=>x.id===id))&&eq(v.port_gap_rows,prev.port_gap_rows)&&eq(v.counts,prev.counts)&&v.new_binding_anchors===0,"Rev312 gaps");
 const c=v.ci;req(c.run_id===52026307889&&eq(c.jobs,[{id:160862002840,profile:"OFF",checks:60,conclusion:"success",checkout_verified:true},{id:160862002619,profile:"ON",checks:60,conclusion:"success",checkout_verified:true}])&&c.compile_time_checks_per_profile===3&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52025809088,job_id:160860387444,negative_cases_rejected:15,conclusion:"success"})&&c.previous_docs_run===52025809126&&eq(c.previous_final_regressions,[52025862515,52025862487,52025862486]),"Rev312 CI");return v.counts;
}
console.log("THERMION_OFFLINE_PRINTER_SCHEMA_EVIDENCE "+JSON.stringify(negative305(j("spec/review/TECHNICAL-EVIDENCE-REV312-OFFLINE.json"),validate312,[
 x=>x.source_blobs["tools/offline/printer_advisory_schema.hpp"]="0".repeat(40),x=>x.source_recheck.matched--,x=>x.tested_commit="0".repeat(40),x=>x.previous_offline_evidence.blob_sha="0".repeat(40),x=>x.related_open_bindings.pop(),x=>x.port_gap_rows.pop(),x=>x.new_binding_anchors=1,x=>x.counts.bindings_with_partial_fixture_assertion++,x=>x.ci.jobs[0].checks++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.runtime_binding_verified=true,x=>x.independent_acceptance=true,x=>x.physical_operation_authorized=true
])));

function validate313(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const lp="spec/review/TECHNICAL-EVIDENCE-REV307.json",pp="spec/review/TECHNICAL-EVIDENCE-REV312-OFFLINE.json",prev=JSON.parse(read(lp).content),prior=JSON.parse(read(pp).content);
 const pins={"tools/offline/printer_advisory_pipeline.hpp":"da2b175813c3d6120ff03b52de65147eec397003","tools/test_printer_advisory_pipeline.cpp":"ae256cebd2b3395be479276d6b2e6492ab62aa65",".github/workflows/offline-printer-pipeline.yml":"ec24546ef794f983e93a10bade7101db9976b0ae","tools/offline/printer_advisory_schema.hpp":"4db7564c4427cc8d380fda9501e4892840019ad7","tools/offline/printer_advisory_model.hpp":"4332b307dc1e115cb55b8fc73471e21a65533267","tools/offline/bounded_json_syntax.hpp":"38ffb490c659233238fc95228809f9fa52ebe586","tools/offline/bounded_session_payload.hpp":"cf31d6523ee9f2974928241e8a6fb24e90322f08","tools/offline/transport_session_model.hpp":"79ff7c8a784ff9ece8053608fdc84d3dbf4f32da","spec/MODULE-PORTS.json":"c2a2dfb84359d285d6e76852226c88c73991fd76",[pp]:read(pp).sha,[lp]:read(lp).sha};
 req(eq(v.source_blobs,pins)&&eq(v.source_recheck,{matched:11,total:11}),"Rev313 pins");for(const [p,s] of Object.entries(pins))req(read(p).sha===s,"Rev313 source "+p);
 req(v.schema_version===1&&v.revision===313&&v.status==="OFFLINE_COMPOSED_PRINTER_PIPELINE_VERIFIED_NOT_PORT_BINDING"&&v.scope==="SAME_AGENT_OFFLINE_SERIALIZED_TRANSPORT_SCHEMA_ADVISORY_COMPOSITION"&&v.tested_commit==="a181dc39417f6cdf9ab0935a544da3bc6d3909d7"&&eq(v.previous_verified_ledger,{path:lp,blob_sha:read(lp).sha})&&eq(v.previous_offline_evidence,{path:pp,blob_sha:read(pp).sha}),"Rev313 identity");
 req(v.full_product_admission===false&&v.runtime_binding_verified===false&&v.independent_acceptance===false&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev313 scope");
 req(eq(v.related_open_bindings,[...prior.related_open_bindings,"BIND-57","BIND-58","BIND-59"])&&v.related_open_bindings.every(id=>v.port_gap_rows.some(x=>x.id===id))&&eq(v.port_gap_rows,prev.port_gap_rows)&&eq(v.counts,prev.counts)&&v.new_binding_anchors===0,"Rev313 gaps");
 const c=v.ci;req(c.run_id===52027204205&&eq(c.jobs,[{id:160864860738,profile:"OFF",checks:952,conclusion:"success",checkout_verified:true},{id:160864860467,profile:"ON",checks:952,conclusion:"success",checkout_verified:true}])&&c.compile_time_checks_per_profile===1&&c.warning_and_sanitizer_error_markers===0&&eq(c.initial_candidate,{commit:"414e1363c38f1382cf441a3471e6ca7ec0cc9e65",run_id:52027165815,jobs:[160864735568,160864735883],checks_per_profile:916,conclusion:"success"})&&eq(c.intermediate_candidate,{commit:"30d3eeb77c1f04b0bf2c3efd3546125874e8affb",run_id:52027199780,jobs:[160864846166,160864846349],checks_per_profile:916,conclusion:"success"})&&eq(c.previous_guard,{run_id:52026521221,job_id:160862674690,negative_cases_rejected:14,conclusion:"success"})&&c.previous_docs_run===52026521232&&eq(c.previous_final_regressions,[52026578623,52026578565,52026578582]),"Rev313 CI");return v.counts;
}
console.log("THERMION_OFFLINE_PRINTER_PIPELINE_EVIDENCE "+JSON.stringify(negative305(j("spec/review/TECHNICAL-EVIDENCE-REV313-OFFLINE.json"),validate313,[
 x=>x.source_blobs["tools/offline/printer_advisory_pipeline.hpp"]="0".repeat(40),x=>x.source_recheck.matched--,x=>x.tested_commit="0".repeat(40),x=>x.previous_offline_evidence.blob_sha="0".repeat(40),x=>x.related_open_bindings.pop(),x=>x.port_gap_rows.pop(),x=>x.new_binding_anchors=1,x=>x.counts.bindings_with_partial_fixture_assertion++,x=>x.ci.jobs[0].checks++,x=>x.ci.jobs.pop(),x=>x.ci.intermediate_candidate.checks_per_profile++,x=>x.full_product_admission=true,x=>x.runtime_binding_verified=true,x=>x.independent_acceptance=true,x=>x.physical_operation_authorized=true
])));

function validate314(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const lp="spec/review/TECHNICAL-EVIDENCE-REV307.json",pp="spec/review/TECHNICAL-EVIDENCE-REV313-OFFLINE.json",prev=JSON.parse(read(lp).content),prior=JSON.parse(read(pp).content);
 const pins={"tools/offline/printer_advisory_consumer.hpp":"3c50d3de27f681910811b043a089966aa66c07d9","tools/test_printer_advisory_consumer.cpp":"a29b1e6651ecb35d68ff4427cb221fd93cf4d20f",".github/workflows/offline-advisory-consumer.yml":"caa141005ce16e28b6dc6e7988c5f4a3b1f8b67e","tools/offline/printer_advisory_pipeline.hpp":"da2b175813c3d6120ff03b52de65147eec397003","tools/offline/printer_advisory_schema.hpp":"4db7564c4427cc8d380fda9501e4892840019ad7","tools/offline/printer_advisory_model.hpp":"4332b307dc1e115cb55b8fc73471e21a65533267","tools/offline/bounded_json_syntax.hpp":"38ffb490c659233238fc95228809f9fa52ebe586","tools/offline/bounded_session_payload.hpp":"cf31d6523ee9f2974928241e8a6fb24e90322f08","tools/offline/transport_session_model.hpp":"79ff7c8a784ff9ece8053608fdc84d3dbf4f32da","spec/MODULE-PORTS.json":"c2a2dfb84359d285d6e76852226c88c73991fd76",[pp]:read(pp).sha,[lp]:read(lp).sha};
 req(eq(v.source_blobs,pins)&&eq(v.source_recheck,{matched:12,total:12}),"Rev314 pins");for(const [p,s] of Object.entries(pins))req(read(p).sha===s,"Rev314 source "+p);
 req(v.schema_version===1&&v.revision===314&&v.status==="OFFLINE_ADVISORY_CONSUMER_RECHECK_VERIFIED_NOT_PORT_BINDING"&&v.scope==="SAME_AGENT_OFFLINE_LIVE_IDENTITY_AND_INDEPENDENT_CONSUMER_FRESHNESS"&&v.tested_commit==="ce9cb4f3896c684387f3701ea6ce12cd88908582"&&eq(v.previous_verified_ledger,{path:lp,blob_sha:read(lp).sha})&&eq(v.previous_offline_evidence,{path:pp,blob_sha:read(pp).sha}),"Rev314 identity");
 req(v.full_product_admission===false&&v.runtime_binding_verified===false&&v.independent_acceptance===false&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev314 scope");
 req(eq(v.related_open_bindings,prior.related_open_bindings)&&v.related_open_bindings.every(id=>v.port_gap_rows.some(x=>x.id===id))&&eq(v.port_gap_rows,prev.port_gap_rows)&&eq(v.counts,prev.counts)&&v.new_binding_anchors===0,"Rev314 gaps");
 const c=v.ci;req(c.run_id===52027812686&&eq(c.jobs,[{id:160866802611,profile:"OFF",checks:543,conclusion:"success",checkout_verified:true},{id:160866802178,profile:"ON",checks:543,conclusion:"success",checkout_verified:true}])&&c.compile_time_checks_per_profile===1&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52027447339,job_id:160865639691,negative_cases_rejected:15,conclusion:"success"})&&c.previous_docs_run===52027447285&&eq(c.previous_final_regressions,[52027502880,52027502971,52027502871]),"Rev314 CI");return v.counts;
}
console.log("THERMION_OFFLINE_ADVISORY_CONSUMER_EVIDENCE "+JSON.stringify(negative305(j("spec/review/TECHNICAL-EVIDENCE-REV314-OFFLINE.json"),validate314,[
 x=>x.source_blobs["tools/offline/printer_advisory_consumer.hpp"]="0".repeat(40),x=>x.source_recheck.matched--,x=>x.tested_commit="0".repeat(40),x=>x.previous_offline_evidence.blob_sha="0".repeat(40),x=>x.related_open_bindings.pop(),x=>x.port_gap_rows.pop(),x=>x.new_binding_anchors=1,x=>x.counts.bindings_with_partial_fixture_assertion++,x=>x.ci.jobs[0].checks++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.runtime_binding_verified=true,x=>x.independent_acceptance=true,x=>x.physical_operation_authorized=true
])));

function validate315(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const lp="spec/review/TECHNICAL-EVIDENCE-REV307.json",pp="spec/review/TECHNICAL-EVIDENCE-REV314-OFFLINE.json",prev=JSON.parse(read(lp).content),prior=JSON.parse(read(pp).content);
 const pins={"tools/offline/versioned_printer_advisory.hpp":"980c6ae378963ad5b066aa39254def395add3699","tools/test_versioned_printer_advisory.cpp":"1b2db68a598854a6bf1d707eba72d76845fa87d4",".github/workflows/offline-versioned-advisory.yml":"f2b1c15898a08c173ec507f45cd0b46d50484900","tools/offline/printer_advisory_consumer.hpp":"3c50d3de27f681910811b043a089966aa66c07d9","tools/offline/printer_advisory_pipeline.hpp":"da2b175813c3d6120ff03b52de65147eec397003","tools/offline/printer_advisory_schema.hpp":"4db7564c4427cc8d380fda9501e4892840019ad7","tools/offline/printer_advisory_model.hpp":"4332b307dc1e115cb55b8fc73471e21a65533267","tools/offline/bounded_json_syntax.hpp":"38ffb490c659233238fc95228809f9fa52ebe586","tools/offline/bounded_session_payload.hpp":"cf31d6523ee9f2974928241e8a6fb24e90322f08","tools/offline/transport_session_model.hpp":"79ff7c8a784ff9ece8053608fdc84d3dbf4f32da","spec/MODULE-PORTS.json":"c2a2dfb84359d285d6e76852226c88c73991fd76",[pp]:read(pp).sha,[lp]:read(lp).sha};
 req(eq(v.source_blobs,pins)&&eq(v.source_recheck,{matched:13,total:13}),"Rev315 pins");for(const [p,s] of Object.entries(pins))req(read(p).sha===s,"Rev315 source "+p);
 req(v.schema_version===1&&v.revision===315&&v.status==="OFFLINE_VERSIONED_ADVISORY_VERIFIED_NOT_PORT_BINDING"&&v.scope==="SAME_AGENT_OFFLINE_PER_FIELD_ACCEPTED_SEQUENCE_AND_ABA_RECHECK"&&v.tested_commit==="98cb5d4406c01794a3b7636995aca25604397a2f"&&eq(v.previous_verified_ledger,{path:lp,blob_sha:read(lp).sha})&&eq(v.previous_offline_evidence,{path:pp,blob_sha:read(pp).sha}),"Rev315 identity");
 req(v.full_product_admission===false&&v.runtime_binding_verified===false&&v.independent_acceptance===false&&v.product_acceptance===false&&v.physical_operation_authorized===false,"Rev315 scope");
 req(eq(v.related_open_bindings,prior.related_open_bindings)&&v.related_open_bindings.every(id=>v.port_gap_rows.some(x=>x.id===id))&&eq(v.port_gap_rows,prev.port_gap_rows)&&eq(v.counts,prev.counts)&&v.new_binding_anchors===0,"Rev315 gaps");
 const c=v.ci;req(c.run_id===52028437888&&eq(c.jobs,[{id:160868849699,profile:"OFF",checks:820,conclusion:"success",checkout_verified:true},{id:160868849562,profile:"ON",checks:820,conclusion:"success",checkout_verified:true}])&&c.compile_time_checks_per_profile===1&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52028027144,job_id:160867497080,negative_cases_rejected:14,conclusion:"success"})&&c.previous_docs_run===52028027157&&eq(c.previous_final_regressions,[52028078124,52028078151,52028078077]),"Rev315 CI");return v.counts;
}
function validate315Preparation(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const paths=["spec/MODULE-PORTS.json","spec/review/TECHNICAL-EVIDENCE-REV307.json","spec/review/TECHNICAL-EVIDENCE-REV315-OFFLINE.json","DEVELOPMENT-ROLE-POLICY.json","spec/review/P0-ACTIVE-SCOPE-2026-12-27.json","DEVELOPMENT-WORKFLOW.md"];
 // The living workflow navigation can change after this desk snapshot.
 // Its historical pin and the role policy (now additively extended by
 // the owner) are resolved in the exact receipt-introducing tree;
 // the other four immutable source pins still require the live blobs.
 const pins=Object.fromEntries(paths.map(p=>[p,p==="DEVELOPMENT-WORKFLOW.md"||p==="DEVELOPMENT-ROLE-POLICY.json"?historicalBlob("3543d6e2ce863b7528c2e86fa4a6682ccaef21ea",p):read(p).sha]));req(eq(v.sources,pins),"Rev315 preparation pins");
 const ports=JSON.parse(read(paths[0]).content).bindings,prev=JSON.parse(read(paths[1]).content),e=JSON.parse(read(paths[2]).content),policy=JSON.parse(read(paths[3]).content),p0=JSON.parse(read(paths[4]).content);
 req(v.schema_version===1&&v.revision===315&&v.status==="DESK_PREPARATION_ONLY_NOT_PRODUCT_ADMISSION"&&v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false&&policy.full_product_admission===false&&p0.constraints.physical_operation_authorized===false,"Rev315 preparation scope");
 req(v.rows.length===25&&eq(v.rows.map(x=>x.id),prev.port_gap_rows.map(x=>x.id)),"Rev315 preparation coverage");
 for(const x of v.rows){const p=ports[Number(x.id.slice(5))-1];req(x.port===p.id&&x.provider===p.provider&&eq(x.consumers,p.consumers)&&x.kind===p.kind&&eq(p.profiles,["product_candidate"])&&x.profile==="product_candidate"&&x.admission==="NOT_ADMITTED"&&x.runtime_binding_verified===false&&x.physical_operation_authorized===false&&x.product_acceptance===false&&x.rev315_related_offline_evidence===e.related_open_bindings.includes(x.id)&&typeof x.offline_preparation==="string"&&x.offline_preparation.length>20&&typeof x.remaining_product_evidence==="string"&&x.remaining_product_evidence.length>20,"Rev315 preparation row "+x.id);}
 req(eq(v.counts,{remaining_product_candidate_ports:25,rev315_related_offline_ports:7,admitted_ports:0,new_binding_anchors:0,technical_gaps:41,formal_pending:249,active_p0:4}),"Rev315 preparation counts");return v.counts;
}
console.log("THERMION_OFFLINE_VERSIONED_ADVISORY_EVIDENCE "+JSON.stringify(negative305(j("spec/review/TECHNICAL-EVIDENCE-REV315-OFFLINE.json"),validate315,[
 x=>x.source_blobs["tools/offline/versioned_printer_advisory.hpp"]="0".repeat(40),x=>x.source_recheck.matched--,x=>x.tested_commit="0".repeat(40),x=>x.previous_offline_evidence.blob_sha="0".repeat(40),x=>x.related_open_bindings.pop(),x=>x.port_gap_rows.pop(),x=>x.new_binding_anchors=1,x=>x.counts.bindings_with_partial_fixture_assertion++,x=>x.ci.jobs[0].checks++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.runtime_binding_verified=true,x=>x.independent_acceptance=true,x=>x.physical_operation_authorized=true
])));
console.log("THERMION_PRODUCT_PREPARATION_EVIDENCE "+JSON.stringify(negative305(j("spec/review/PRODUCT-CANDIDATE-PREPARATION-REV315.json"),validate315Preparation,[
 x=>x.sources["spec/MODULE-PORTS.json"]="0".repeat(40),x=>x.sources["DEVELOPMENT-WORKFLOW.md"]="0".repeat(40),x=>x.rows.pop(),x=>x.rows[0].provider="thm_api",x=>x.rows[0].admission="ADMITTED",x=>x.rows[0].profile="host_mock",x=>x.rows[0].runtime_binding_verified=true,x=>x.rows[0].remaining_product_evidence="",x=>x.rows[0].rev315_related_offline_evidence=true,x=>x.counts.admitted_ports=1,x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate316Policy(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const paths=["DEVELOPMENT-ROLE-POLICY.json","DEVELOPMENT-WORKFLOW.json","spec/review/P0-ACTIVE-SCOPE-2026-12-27.json","spec/review/TECHNICAL-EVIDENCE-REV307.json","spec/review/TECHNICAL-EVIDENCE-REV275.json","spec/review/PRODUCT-CANDIDATE-PREPARATION-REV315.json"];
 req(eq(v.sources,Object.fromEntries(paths.map(p=>[p,p==="DEVELOPMENT-ROLE-POLICY.json"?historicalBlob("e9cd6505a4cc3ce46b3902eabeacf5252e1e607f",p):read(p).sha]))),"Rev316 source pins");
 const prev=JSON.parse(read(paths[3]).content),prep=JSON.parse(read(paths[5]).content),rows=JSON.parse(read(paths[4]).content).rows.filter(x=>x.disposition==="RETAINED_REQUIRED_EVIDENCE_OPEN");
 req(v.schema_version===1&&v.revision===316&&v.id==="THM-POL-002"&&v.status==="ACTIVE_SOFTWARE_FIRST_OWNER_DIRECTIVE"&&v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev316 scope");
 req(v.software_rows.length===25&&eq(v.software_rows.map(x=>x.id),prev.port_gap_rows.map(x=>x.id)),"Rev316 software inventory");
 for(const x of v.software_rows){const p=prep.rows.find(y=>y.id===x.id);req(p&&x.port===p.port&&x.provider===p.provider&&eq(x.consumers,p.consumers)&&x.software_task===p.offline_preparation&&x.software_status==="OPEN"&&x.software_closure.length===4&&x.final_field_evidence===p.remaining_product_evidence&&x.final_field_status==="DEFERRED_OR_SCOPE_EXCLUDED"&&x.product_acceptance===false,"Rev316 software row "+x.id);}
 req(eq(v.waves.map(x=>x.id),[1,2,3,4,5])&&eq(v.waves.map(x=>x.ports),[7,13,4,1,0])&&v.software_rows.every(x=>[1,2,3,4].includes(x.wave))&&v.waves.slice(0,4).every(x=>x.ports===v.software_rows.filter(y=>y.wave===x.id).length),"Rev316 waves");
 req(v.historical_requirement_rows.length===16&&eq(v.historical_requirement_rows.map(x=>x.id),rows.map(x=>x.id))&&v.historical_requirement_rows.every(x=>x.historical_acceptance===false&&x.active_software_status==="REASSESS_SOFTWARE_SUBTASKS_ONLY"),"Rev316 historical requirements");
 req(eq(v.counts,{software_work_packages:25,software_work_packages_closed:0,historical_partial_evidence_gaps:41,historical_formal_pending:249,active_p0_work_items:4}),"Rev316 counts");return v.counts;
}
console.log("THERMION_SOFTWARE_FIRST_POLICY "+JSON.stringify(negative305(j("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json"),validate316Policy,[
 x=>x.sources["DEVELOPMENT-ROLE-POLICY.json"]="0".repeat(40),x=>x.software_rows.pop(),x=>x.software_rows[0].software_status="DONE",x=>x.software_rows[0].final_field_status="PASS",x=>x.software_rows[0].wave=5,x=>x.waves[4].ports=1,x=>x.historical_requirement_rows.pop(),x=>x.historical_requirement_rows[0].historical_acceptance=true,x=>x.counts.software_work_packages_closed=1,x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate316Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const lp="spec/review/TECHNICAL-EVIDENCE-REV307.json",pp="spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json",prev=JSON.parse(read(lp).content),policy=JSON.parse(read(pp).content);
 const pins={"firmware/software_candidate/components/thm_contracts/include/thm/flash_lease.hpp":"8742dbac60753caa2fd295a8714b564fa36c9eb3","firmware/software_candidate/components/thm_storage/include/thm/flash_lease_owner.hpp":"0019537f260b932f7df0de6351f6d4a7cd3494b6","firmware/software_candidate/components/thm_storage/flash_lease_owner.cpp":"c343037af63d15eb1b4c8af648519c1f96fd13e3","firmware/software_candidate/components/thm_update/include/thm/update_lease_session.hpp":"2de42e8af5553f364a8530a355bbe18b9a50ae02","firmware/software_candidate/components/thm_update/update_lease_session.cpp":"1d408f7921044b9e4cc09a90eb7d7396fac0c7a2","firmware/software_candidate/tests/flash_lease_tests.cpp":"24aac9109a281ff43a5fa395054fd5106fa46129","firmware/software_candidate/CMakeLists.txt":"d8dd24918d75d9eb068c7169f038ebca53ec60ac",".github/workflows/software-candidate.yml":"37012daadfbb5c7edbdc4fd7cf08e6dacd3b7d53",[pp]:read(pp).sha,"spec/MODULE-PORTS.json":"c2a2dfb84359d285d6e76852226c88c73991fd76",[lp]:read(lp).sha};
 req(eq(v.source_blobs,pins)&&eq(v.source_recheck,{matched:11,total:11}),"Rev316 closure pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("e8714e4c7a822fa98d629c0484b213cc53453952",p)===s,"Rev316 closure source "+p);
 req(v.schema_version===1&&v.revision===316&&v.status==="SOFTWARE_WORK_PACKAGE_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="e8714e4c7a822fa98d629c0484b213cc53453952","Rev316 closure identity");
 const t=v.software_task,b=policy.software_rows.find(x=>x.id==="BIND-38");
 req(t.id===b.id&&t.port===b.port&&t.provider===b.provider&&eq([t.consumer],b.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),b.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev316 closure task");
 req(eq(v.software_inventory,{total:25,closed_ids:["BIND-38"],closed:1,remaining:24})&&eq(v.historical_counts,prev.counts)&&eq(v.historical_port_gap_rows,prev.port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev316 closure count separation");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev316 closure scope");
 const c=v.ci;req(c.run_id===52029543323&&eq(c.jobs,[{id:160872422444,profile:"OFF",checks:35,conclusion:"success",checkout_verified:true},{id:160872422128,profile:"ON",checks:35,conclusion:"success",checkout_verified:true}])&&c.compile_time_checks_per_profile===3&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_final_regressions,[52028934293,52028934219,52028934228]),"Rev316 closure CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_CLOSURE_EVIDENCE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV316.json"),validate316Closure,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_storage/flash_lease_owner.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.software_task.id="BIND-39",x=>x.software_task.closure[0].result="FAIL",x=>x.software_task.final_field_status="PASS",x=>x.software_inventory.closed++,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.jobs[0].checks++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true
])));

function validate317(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV316.json",policyPath="spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json",prev=JSON.parse(read(pp).content),policy=JSON.parse(read(policyPath).content);
 const candidatePaths=["firmware/software_candidate/components/thm_contracts/include/thm/maintenance_authority.hpp","firmware/software_candidate/components/thm_modes/include/thm/maintenance_intent_owner.hpp","firmware/software_candidate/components/thm_modes/maintenance_intent_owner.cpp","firmware/software_candidate/components/thm_safety/include/thm/maintenance_admission_owner.hpp","firmware/software_candidate/components/thm_safety/maintenance_admission_owner.cpp","firmware/software_candidate/components/thm_update/include/thm/maintenance_session.hpp","firmware/software_candidate/components/thm_update/maintenance_session.cpp","firmware/software_candidate/tests/maintenance_session_tests.cpp","firmware/software_candidate/maintenance/CMakeLists.txt",".github/workflows/software-maintenance.yml","firmware/host/components/thm_modes/mock_modes.cpp","firmware/host/components/thm_modes/include/thm/mock_modes.hpp","firmware/host/components/thm_safety/mock_safety.cpp","firmware/host/components/thm_safety/include/thm/mock_safety.hpp","firmware/host/components/thm_sensor/mock_sensor.cpp","firmware/host/components/thm_sensor/include/thm/mock_sensor.hpp","firmware/host/components/thm_contracts/include/thm/contracts.hpp","firmware/host/components/thm_contracts/include/thm/mode_contracts.hpp","firmware/host/components/thm_contracts/include/thm/safety_contracts.hpp","firmware/host/components/thm_contracts/include/thm/sensor_contracts.hpp","firmware/host/components/thm_contracts/include/thm/fault_record_contracts.hpp"];
 const pins={...prev.source_blobs,[pp]:read(pp).sha,...Object.fromEntries(candidatePaths.map(p=>[p,historicalBlob("76634c54bff414a680c0c8a8eb36b2012135eaeb",p)]))};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===33&&eq(v.source_recheck,{matched:33,total:33}),"Rev317 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("76634c54bff414a680c0c8a8eb36b2012135eaeb",p)===s,"Rev317 source "+p);
 req(v.schema_version===1&&v.revision===317&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="76634c54bff414a680c0c8a8eb36b2012135eaeb"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha}),"Rev317 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-36","BIND-37"]),"Rev317 tasks");
 for(const t of v.software_tasks){const b=policy.software_rows.find(x=>x.id===t.id);req(b&&t.port===b.port&&t.provider===b.provider&&eq(t.consumers,b.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),b.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev317 task "+t.id);}
 const ids=[...prev.software_inventory.closed_ids,...v.software_tasks.map(x=>x.id)];req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:3,remaining:22})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev317 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev317 scope");
 const c=v.ci;req(c.run_id===52030413191&&eq(c.jobs,[{id:160875250382,profile:"OFF",maintenance_checks:58,flash_lease_regression_checks:35,conclusion:"success",checkout_verified:true},{id:160875250609,profile:"ON",maintenance_checks:58,flash_lease_regression_checks:35,conclusion:"success",checkout_verified:true}])&&c.new_compile_time_checks_per_profile===3&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52029844838,job_id:160873384585,negative_cases_rejected:12,conclusion:"success"})&&c.previous_docs_run===52029844858&&eq(c.previous_final_regressions,[52029898149,52029898103,52029898109]),"Rev317 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_MAINTENANCE_EVIDENCE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV317.json"),validate317,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_update/maintenance_session.cpp"]="0".repeat(40),x=>x.source_recheck.matched--,x=>x.tested_commit="0".repeat(40),x=>x.previous_closure.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[0].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_inventory.closed_ids.push("BIND-39"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.jobs[0].maintenance_checks++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate318(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV317.json",policyPath="spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json",prev=JSON.parse(read(pp).content),policy=JSON.parse(read(policyPath).content);
 const newPins={"firmware/software_candidate/components/thm_contracts/include/thm/boot_evidence.hpp":"3e94325c6a5fcd502cbc4902da11f6997128639c","firmware/software_candidate/components/thm_platform/include/thm/boot_evidence_owner.hpp":"0c05c854b1165e97e57d3d6615dc0af767ef135b","firmware/software_candidate/components/thm_platform/boot_evidence_owner.cpp":"5c97271a426beeacde4d3cafbd4f0eaafd58a125","firmware/software_candidate/components/thm_contracts/include/thm/update_request.hpp":"9203c48e8cdd879092b5f53ac13f34757474667d","firmware/software_candidate/components/thm_update/include/thm/update_request_owner.hpp":"5f43ebb3dadff2ae8100cacb923c08eb8d5729d1","firmware/software_candidate/components/thm_update/update_request_owner.cpp":"2ed3ec0caadfb0a3832abb18f96e99d5121f22fa","firmware/software_candidate/components/thm_api/include/thm/update_request_client.hpp":"89523aad88befc62e78605b641173b04fb0eb731","firmware/software_candidate/components/thm_api/update_request_client.cpp":"c1e0f3b3e1e0ea523cb2cb5ddeb0d96376805252","firmware/software_candidate/tests/update_request_tests.cpp":"3ae687038df0e84582d4e36e0002c02c2a6b8ea4","firmware/software_candidate/update/CMakeLists.txt":"1e95aa0ddbbacbf05a25df74c6896896943969ee",".github/workflows/software-update.yml":"91f87e60e1ed82e80628a50f44566074c644b4ba"};
 const pins={...prev.source_blobs,[pp]:read(pp).sha,...newPins};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===45&&eq(v.source_recheck,{matched:45,total:45}),"Rev318 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("64e8590480a1adf98641e8650e21fcb940d34784",p)===s,"Rev318 source "+p);
 req(v.schema_version===1&&v.revision===318&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="64e8590480a1adf98641e8650e21fcb940d34784"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha}),"Rev318 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-39","BIND-60"]),"Rev318 tasks");
 for(const t of v.software_tasks){const b=policy.software_rows.find(x=>x.id===t.id);req(b&&t.port===b.port&&t.provider===b.provider&&eq(t.consumers,b.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),b.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev318 task "+t.id);}
 const ids=[...prev.software_inventory.closed_ids,...v.software_tasks.map(x=>x.id)];req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:5,remaining:20})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev318 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev318 scope");
 const c=v.ci;req(c.run_id===52031149928&&eq(c.jobs,[{id:160877684034,profile:"OFF",update_request_checks:48,maintenance_regression_checks:58,flash_lease_regression_checks:35,conclusion:"success",checkout_verified:true},{id:160877684238,profile:"ON",update_request_checks:48,maintenance_regression_checks:58,flash_lease_regression_checks:35,conclusion:"success",checkout_verified:true}])&&c.new_compile_time_checks_per_profile===3&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52030717073,job_id:160876257974,negative_cases_rejected:16,conclusion:"success"})&&c.previous_docs_run===52030717082&&eq(c.previous_final_regressions,[52030762817,52030762772,52030762859]),"Rev318 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_UPDATE_EVIDENCE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV318.json"),validate318,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_update/update_request_owner.cpp"]="0".repeat(40),x=>x.source_recheck.matched--,x=>x.tested_commit="0".repeat(40),x=>x.previous_closure.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[0].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_inventory.closed_ids.push("BIND-61"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.jobs[0].update_request_checks++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate324Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV318.json",lp="spec/review/SOFTWARE-CLOSURE-REV321-LOCAL.json",prev=JSON.parse(read(pp).content),local=JSON.parse(read(lp).content),policy=JSON.parse(read("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json").content);
 const extra=["firmware/software_candidate/config_status/CMakeLists.txt",".github/workflows/software-config-status.yml","spec/review/SOFTWARE-CLOSURE-REV320-PENDING.json"];
 const pins={...prev.source_blobs,...local.local_integration.source_blobs,...Object.fromEntries(extra.map(p=>[p,historicalBlob("08b3378b9b4dcd62910d3fe26c3dafed2fb65f86",p)]))};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===60,"Rev324 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("08b3378b9b4dcd62910d3fe26c3dafed2fb65f86",p)===s,"Rev324 source "+p);
 req(v.schema_version===1&&v.revision===324&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="08b3378b9b4dcd62910d3fe26c3dafed2fb65f86"&&v.previous_closure===pp&&eq(v.local_receipt,{path:lp,blob_sha:read(lp).sha}),"Rev324 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-61","BIND-62"]),"Rev324 tasks");
 for(const t of v.software_tasks){const b=policy.software_rows.find(x=>x.id===t.id);req(b&&t.port===b.port&&t.provider===b.provider&&eq(t.consumers,b.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),b.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev324 task "+t.id);}
 const ids=[...prev.software_inventory.closed_ids,...v.software_tasks.map(x=>x.id)];
 req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:7,remaining:18})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev324 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev324 scope");
 const c=v.ci;req(c.run_id===52034177598&&eq(c.jobs,[{id:160887522117,profile:"OFF",conclusion:"success",checkout_verified:true},{id:160887521811,profile:"ON",conclusion:"success",checkout_verified:true}])&&eq(c.checks_per_profile,{config_status:67,update_request:48,maintenance:58,flash_lease:35,total:208})&&c.ctest_passed_per_profile===4&&c.warning_and_sanitizer_error_markers===0,"Rev324 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_CONFIG_STATUS_CLOSURE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV324.json"),validate324Closure,[
 x=>x.source_blobs["firmware/software_candidate/tests/maintenance_config_status_tests.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.local_receipt.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[0].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_inventory.closed_ids.push("BIND-20"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.checks_per_profile.total++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate327Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV324.json",lp="spec/review/SOFTWARE-NETWORK-REV324-LOCAL.json",prev=JSON.parse(read(pp).content),local=JSON.parse(read(lp).content),policy=JSON.parse(read("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json").content);
 const pins={...local.local_verification.source_blobs,".github/workflows/software-network.yml":local.ci.workflow_blob};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===10,"Rev327 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("bd906e03be7ff37494ba769c18b78d370db1733a",p)===s,"Rev327 source "+p);
 req(v.schema_version===1&&v.revision===327&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="bd906e03be7ff37494ba769c18b78d370db1733a"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha})&&eq(v.local_receipt,{path:lp,blob_sha:read(lp).sha}),"Rev327 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-20"]),"Rev327 task");
 const t=v.software_tasks[0],b=policy.software_rows.find(x=>x.id===t.id);
 req(b&&t.port===b.port&&t.provider===b.provider&&eq(t.consumers,b.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),b.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev327 task scope");
 const ids=[...prev.software_inventory.closed_ids,t.id];req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:8,remaining:17})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev327 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev327 scope");
 const c=v.ci;req(c.run_id===52036970810&&eq(c.jobs,[{id:160896590680,profile:"OFF",checks:30,conclusion:"success",checkout_verified:true},{id:160896591043,profile:"ON",checks:30,conclusion:"success",checkout_verified:true}])&&c.ctest_passed_per_profile===1&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52037252590,job_id:160897495227,negative_cases_rejected:15,conclusion:"success"}),"Rev327 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_NETWORK_CLOSURE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV327.json"),validate327Closure,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_wifi/network_status_owner.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.local_receipt.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[0].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_inventory.closed_ids.push("BIND-57"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.jobs[0].checks++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate330Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV327.json",lp="spec/review/SOFTWARE-AUTH-REV330-LOCAL.json",prev=JSON.parse(read(pp).content),local=JSON.parse(read(lp).content),policy=JSON.parse(read("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json").content);
 const pins={...local.local_verification.source_blobs,".github/workflows/software-authentication.yml":local.ci.workflow_blob};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===54,"Rev330 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("efd39b2bc748c8aa9ee90da9756e5893c96398b4",p)===s,"Rev330 source "+p);
 req(v.schema_version===1&&v.revision===330&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="efd39b2bc748c8aa9ee90da9756e5893c96398b4"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha})&&eq(v.local_receipt,{path:lp,blob_sha:read(lp).sha}),"Rev330 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-28"]),"Rev330 task");
 const t=v.software_tasks[0],b=policy.software_rows.find(x=>x.id===t.id);
 req(b&&t.port===b.port&&t.provider===b.provider&&eq(t.consumers,b.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),b.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev330 task scope");
 const ids=[...prev.software_inventory.closed_ids,t.id];req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:9,remaining:16})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev330 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev330 scope");
 const c=v.ci;req(c.run_id===52043556711&&eq(c.jobs,[{id:160917721318,profile:"OFF",conclusion:"success",checkout_verified:true},{id:160917720873,profile:"ON",conclusion:"success",checkout_verified:true}])&&eq(c.checks_per_profile,{authentication:139,api:771,advisory:679,protocol:586,http:113,transport:165,network:30,total:2483})&&c.ctest_passed_per_profile===7&&c.warning_and_sanitizer_error_markers===0,"Rev330 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_CREDENTIAL_CLOSURE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV330.json"),validate330Closure,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_auth/api_signature_grant.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.local_receipt.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[0].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_inventory.closed_ids.push("BIND-23"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.checks_per_profile.total++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate331Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV330.json",lp="spec/review/SOFTWARE-AUTH-REV330-LOCAL.json",prev=JSON.parse(read(pp).content),local=JSON.parse(read(lp).content),policy=JSON.parse(read("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json").content);
 const b="firmware/software_candidate/",extra={"components/thm_api/include/thm/signed_api_ingress.hpp":"33c653a090e04d9163805a4de49a56241978abd4","components/thm_api/signed_api_ingress.cpp":"73bf8ace50c6871e689f6ec453b3248e25706e52","tests/signed_api_tests.cpp":"860931865327ce9247b8323ef26a1d711bc4995e","signed_api/CMakeLists.txt":"68ac7f26db252315a0cbdfdd2b12f843936e0eb0"};
 const pins={...local.local_verification.source_blobs,...Object.fromEntries(Object.entries(extra).map(([p,s])=>[b+p,s])),".github/workflows/software-signed-api.yml":"bd93112cd2e5f8a86aba5d155f30825a537e41b3"};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===58,"Rev331 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("406f389e447f37855e14bf4c05874bb8d9e8054c",p)===s,"Rev331 source "+p);
 req(v.schema_version===1&&v.revision===331&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="406f389e447f37855e14bf4c05874bb8d9e8054c"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha})&&eq(v.previous_local_receipt,{path:lp,blob_sha:read(lp).sha}),"Rev331 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-23","BIND-25"]),"Rev331 tasks");
 for(const t of v.software_tasks){const q=policy.software_rows.find(x=>x.id===t.id);req(q&&t.port===q.port&&t.provider===q.provider&&eq(t.consumers,q.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),q.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev331 scope");}
 const ids=[...prev.software_inventory.closed_ids,...v.software_tasks.map(x=>x.id)];req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:11,remaining:14})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev331 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev331 acceptance");
 const counts={signed_api:1354,authentication:139,api:771,advisory:679,protocol:586,http:113,transport:165,network:30,total:3837};
 const l=v.local_verification;req(l.source_and_build_blob_matches===57&&l.runtime_checks_total===7674&&l.warning_and_sanitizer_error_markers===0&&eq(l.profiles,["OFF","ON"].map(profile=>({profile,checks:counts,ctest_passed:8,exit_code:0}))),"Rev331 local tests");
 const c=v.ci;req(c.run_id===52045073501&&eq(c.jobs,[{id:160922628469,profile:"OFF",conclusion:"success",checkout_verified:true},{id:160922628823,profile:"ON",conclusion:"success",checkout_verified:true}])&&eq(c.checks_per_profile,counts)&&c.ctest_passed_per_profile===8&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52043996075,job_id:160919142324,negative_cases_rejected:15,conclusion:"success"})&&c.previous_docs_run===52043996066,"Rev331 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_SIGNED_API_CLOSURE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV331.json"),validate331Closure,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_api/signed_api_ingress.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.previous_local_receipt.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[0].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_inventory.closed_ids.push("BIND-24"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.checks_per_profile.total++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true,x=>x.local_verification.runtime_checks_total++,x=>x.local_verification.profiles[0].exit_code=1
])));

function validate333Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV331.json",lp="spec/review/SOFTWARE-PROVISIONING-REV332-LOCAL.json",prev=JSON.parse(read(pp).content),local=JSON.parse(read(lp).content),policy=JSON.parse(read("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json").content);
 const pins={...local.local_verification.source_blobs,".github/workflows/software-provisioning.yml":local.ci.workflow_blob};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===65,"Rev333 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("e90202c2691e9b7e0e3855ec3a92a4ea9396a519",p)===s,"Rev333 source "+p);
 req(v.schema_version===1&&v.revision===333&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="e90202c2691e9b7e0e3855ec3a92a4ea9396a519"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha})&&eq(v.local_receipt,{path:lp,blob_sha:read(lp).sha}),"Rev333 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-27"]),"Rev333 tasks");
 const t=v.software_tasks[0],q=policy.software_rows.find(x=>x.id===t.id);req(q&&t.port===q.port&&t.provider===q.provider&&eq(t.consumers,q.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),q.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev333 task scope");
 const ids=[...prev.software_inventory.closed_ids,t.id];req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:12,remaining:13})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev333 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev333 acceptance");
 const c=v.ci,counts={wifi_setup:70,signed_api:1354,authentication:139,api:771,advisory:679,protocol:586,http:113,transport:165,network:30,total:3907};
 req(c.run_id===52046380539&&eq(c.jobs,[{id:160926860625,profile:"OFF",conclusion:"success",checkout_verified:true},{id:160926860418,profile:"ON",conclusion:"success",checkout_verified:true}])&&eq(c.checks_per_profile,counts)&&c.ctest_passed_per_profile===9&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52045557088,job_id:160924183083,negative_cases_rejected:17,conclusion:"success"})&&c.previous_docs_run===52045557117,"Rev333 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_WIFI_SETUP_CLOSURE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV333.json"),validate333Closure,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_wifi/wifi_setup_owner.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.local_receipt.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[0].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_inventory.closed_ids.push("BIND-26"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.checks_per_profile.total++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate334Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV333.json",lp="spec/review/SOFTWARE-CONFIG-API-REV333-LOCAL.json",prev=JSON.parse(read(pp).content),local=JSON.parse(read(lp).content),policy=JSON.parse(read("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json").content);
 const pins={...local.local_verification.source_blobs,".github/workflows/software-config-api.yml":local.ci.workflow_blob};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===75,"Rev334 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("1da7877d6e958800ec1bd696bfce5689f646f87a",p)===s,"Rev334 source "+p);
 req(v.schema_version===1&&v.revision===334&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="1da7877d6e958800ec1bd696bfce5689f646f87a"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha})&&eq(v.local_receipt,{path:lp,blob_sha:read(lp).sha}),"Rev334 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-26"]),"Rev334 tasks");
 const t=v.software_tasks[0],q=policy.software_rows.find(x=>x.id===t.id);req(q&&t.port===q.port&&t.provider===q.provider&&eq(t.consumers,q.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),q.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev334 task scope");
 const ids=[...prev.software_inventory.closed_ids,t.id];req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:13,remaining:12})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev334 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev334 acceptance");
 const c=v.ci,counts={config_api:47,wifi_setup:70,signed_api:1354,authentication:139,api:771,advisory:679,protocol:586,http:113,transport:165,network:30,total:3954};
 req(c.run_id===52047484363&&eq(c.jobs,[{id:160930439525,profile:"OFF",conclusion:"success",checkout_verified:true},{id:160930439772,profile:"ON",conclusion:"success",checkout_verified:true}])&&eq(c.checks_per_profile,counts)&&c.ctest_passed_per_profile===10&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52047724072,job_id:160931210165,negative_cases_rejected:15,conclusion:"success"})&&c.previous_docs_run===52047724125,"Rev334 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_PREFERENCE_API_CLOSURE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV334.json"),validate334Closure,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_config/preference_api_owner.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.local_receipt.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[0].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_inventory.closed_ids.push("BIND-24"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.checks_per_profile.total++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate336Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV334.json",lp="spec/review/SOFTWARE-MOONRAKER-REV336-LOCAL.json",prev=JSON.parse(read(pp).content),local=JSON.parse(read(lp).content),policy=JSON.parse(read("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json").content);
 const pins={...local.local_verification.source_blobs,".github/workflows/software-moonraker.yml":local.ci.workflow_blob};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===91,"Rev336 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("f69488c6ee08a3c005fc0472f9f26825ffda98d8",p)===s,"Rev336 source "+p);
 req(v.schema_version===1&&v.revision===336&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="f69488c6ee08a3c005fc0472f9f26825ffda98d8"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha})&&eq(v.local_receipt,{path:lp,blob_sha:read(lp).sha}),"Rev336 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-33"]),"Rev336 task");
 const t=v.software_tasks[0],q=policy.software_rows.find(x=>x.id===t.id);req(q&&t.port===q.port&&t.provider===q.provider&&eq(t.consumers,q.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),q.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev336 task scope");
 const ids=[...prev.software_inventory.closed_ids,t.id];req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:14,remaining:11})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev336 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev336 acceptance");
 const c=v.ci,counts={moonraker:234,loopback_http:29,api_wire:1739,config_api:47,wifi_setup:70,signed_api:1354,authentication:139,api:771,advisory:679,protocol:586,http:113,transport:165,network:30,total:5956};
 req(c.run_id===52050881806&&eq(c.jobs,[{id:160941402903,profile:"OFF",conclusion:"success",checkout_verified:true},{id:160941402659,profile:"ON",conclusion:"success",checkout_verified:true}])&&eq(c.checks_per_profile,counts)&&c.ctest_passed_per_profile===13&&c.warning_and_sanitizer_error_markers===0,"Rev336 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_KLIPPER_ADVISORY_CLOSURE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV336.json"),validate336Closure,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_printer_klipper/moonraker_observation.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.local_receipt.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[0].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_inventory.closed_ids.push("BIND-29"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.checks_per_profile.total++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate337Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV336.json",lp="spec/review/SOFTWARE-PRUSALINK-REV337-LOCAL.json",prev=JSON.parse(read(pp).content),local=JSON.parse(read(lp).content),policy=JSON.parse(read("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json").content);
 const pins={...local.local_verification.source_blobs,".github/workflows/software-prusalink.yml":local.ci.workflow_blob};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===95,"Rev337 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("8fa53024d17d52341661af46178c3aaac2d52918",p)===s,"Rev337 source "+p);
 req(v.schema_version===1&&v.revision===337&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="8fa53024d17d52341661af46178c3aaac2d52918"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha})&&eq(v.local_receipt,{path:lp,blob_sha:read(lp).sha}),"Rev337 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-35"]),"Rev337 task");
 const t=v.software_tasks[0],q=policy.software_rows.find(x=>x.id===t.id);req(q&&t.port===q.port&&t.provider===q.provider&&eq(t.consumers,q.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),q.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev337 task scope");
 const ids=[...prev.software_inventory.closed_ids,t.id];req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:15,remaining:10})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev337 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev337 acceptance");
 const c=v.ci,counts={prusalink:211,moonraker:234,loopback_http:29,api_wire:1739,config_api:47,wifi_setup:70,signed_api:1354,authentication:139,api:771,advisory:679,protocol:586,http:113,transport:165,network:30,total:6167};
 req(c.run_id===52052297710&&eq(c.jobs,[{id:160945968977,profile:"OFF",conclusion:"success",checkout_verified:true},{id:160945969384,profile:"ON",conclusion:"success",checkout_verified:true}])&&eq(c.checks_per_profile,counts)&&c.ctest_passed_per_profile===14&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52051211769,job_id:160942451353,negative_cases_rejected:15,conclusion:"success"})&&c.previous_docs_run===52051211774,"Rev337 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_PRUSA_ADVISORY_CLOSURE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV337.json"),validate337Closure,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_printer_prusa/prusalink_observation.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.local_receipt.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[0].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_inventory.closed_ids.push("BIND-29"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.checks_per_profile.total++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate338Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV337.json",lp="spec/review/SOFTWARE-BAMBU-REV338-LOCAL.json",prev=JSON.parse(read(pp).content),local=JSON.parse(read(lp).content),policy=JSON.parse(read("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json").content);
 const pins={...local.local_verification.source_blobs,".github/workflows/software-bambu-report.yml":local.ci.workflow_blob};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===99,"Rev338 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("c189dd3c09a08d74358d708efa0354bb37049bbb",p)===s,"Rev338 source "+p);
 req(v.schema_version===1&&v.revision===338&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="c189dd3c09a08d74358d708efa0354bb37049bbb"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha})&&eq(v.local_receipt,{path:lp,blob_sha:read(lp).sha}),"Rev338 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-32"]),"Rev338 task");
 const t=v.software_tasks[0],q=policy.software_rows.find(x=>x.id===t.id);req(q&&t.port===q.port&&t.provider===q.provider&&eq(t.consumers,q.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),q.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev338 task scope");
 const ids=[...prev.software_inventory.closed_ids,t.id];req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:16,remaining:9})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev338 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev338 acceptance");
 const c=v.ci,counts={bambu_report:194,prusalink:211,moonraker:234,loopback_http:29,api_wire:1739,config_api:47,wifi_setup:70,signed_api:1354,authentication:139,api:771,advisory:679,protocol:586,http:113,transport:165,network:30,total:6361};
 req(c.run_id===52053695296&&eq(c.jobs,[{id:160950444593,profile:"OFF",conclusion:"success",checkout_verified:true},{id:160950444906,profile:"ON",conclusion:"success",checkout_verified:true}])&&eq(c.checks_per_profile,counts)&&c.ctest_passed_per_profile===15&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52052674735,job_id:160947175508,negative_cases_rejected:15,conclusion:"success"})&&c.previous_docs_run===52052674759,"Rev338 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_BAMBU_ADVISORY_CLOSURE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV338.json"),validate338Closure,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_printer_bambu/native_advisory.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.local_receipt.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[0].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_inventory.closed_ids.push("BIND-29"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.checks_per_profile.total++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate340Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV338.json",lp="spec/review/SOFTWARE-SNAPMAKER-REV340.json",hp="spec/review/SOFTWARE-OUTBOUND-HTTP-REV339-VERIFIED.json",prev=JSON.parse(read(pp).content),local=JSON.parse(read(lp).content),http=JSON.parse(read(hp).content),policy=JSON.parse(read("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json").content);
 const pins={...prev.source_blobs,...http.source_blobs,...local.new_source_blobs};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===109,"Rev340 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("a761462eed64761edec75b176bb6eac7eef09652",p)===s,"Rev340 source "+p);
 req(v.schema_version===1&&v.revision===340&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="a761462eed64761edec75b176bb6eac7eef09652"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha})&&eq(v.local_receipt,{path:lp,blob_sha:read(lp).sha})&&eq(v.prior_http_verification,{path:hp,blob_sha:read(hp).sha}),"Rev340 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-34"]),"Rev340 task");
 const t=v.software_tasks[0],q=policy.software_rows.find(x=>x.id===t.id);req(q&&t.port===q.port&&t.provider===q.provider&&eq(t.consumers,q.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),q.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev340 task scope");
 const ids=[...prev.software_inventory.closed_ids,t.id];req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:17,remaining:8})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev340 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev340 acceptance");
 const c=v.ci,counts={"snapmaker_status":187,"loopback_http_get":35,"bambu_report":194,"prusalink":211,"moonraker":234,"loopback_http":29,"api_wire":1739,"config_api":47,"wifi_setup":70,"signed_api":1354,"authentication":139,"api":771,"advisory":679,"protocol":586,"http":113,"transport":165,"network":30,"total":6583};
 req(c.run_id===52055244593&&eq(c.jobs,[{id:160955427514,profile:"OFF",conclusion:"success",checkout_verified:true},{id:160955427716,profile:"ON",conclusion:"success",checkout_verified:true}])&&eq(c.checks_per_profile,counts)&&c.ctest_passed_per_profile===17&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52054211529,job_id:160952081060,negative_cases_rejected:15,conclusion:"success"})&&c.previous_docs_run===52054211409,"Rev340 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_SNAPMAKER_ADVISORY_CLOSURE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV340.json"),validate340Closure,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_printer_snapmaker/snapmaker_status_observation.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.local_receipt.blob_sha="0".repeat(40),x=>x.prior_http_verification.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[0].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_inventory.closed_ids.push("BIND-29"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.checks_per_profile.total++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate341Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV340.json",lp="spec/review/SOFTWARE-LOOPBACK-MQTT-REV341.json",prev=JSON.parse(read(pp).content),local=JSON.parse(read(lp).content),policy=JSON.parse(read("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json").content);
 const pins={...prev.source_blobs,...local.new_source_blobs};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===114,"Rev341 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("a72956bd396f9365ae65923d8ba48fbfed7fb29a",p)===s,"Rev341 source "+p);
 req(v.schema_version===1&&v.revision===341&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="a72956bd396f9365ae65923d8ba48fbfed7fb29a"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha})&&eq(v.candidate_receipt,{path:lp,blob_sha:read(lp).sha}),"Rev341 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-30","BIND-58"]),"Rev341 tasks");
 for(const t of v.software_tasks){const q=policy.software_rows.find(x=>x.id===t.id);req(q&&t.port===q.port&&t.provider===q.provider&&eq(t.consumers,q.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),q.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev341 scope "+t.id);}
 const ids=[...prev.software_inventory.closed_ids,...v.software_tasks.map(x=>x.id)];req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:19,remaining:6})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev341 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev341 acceptance");
 const c=v.ci,counts={"loopback_mqtt":39,"snapmaker_status":187,"loopback_http_get":35,"bambu_report":194,"prusalink":211,"moonraker":234,"loopback_http":29,"api_wire":1739,"config_api":47,"wifi_setup":70,"signed_api":1354,"authentication":139,"api":771,"advisory":679,"protocol":586,"http":113,"transport":165,"network":30,"total":6622};
 req(c.run_id===52055546742&&eq(c.jobs,[{id:160956389082,profile:"OFF",conclusion:"success",checkout_verified:true},{id:160956389443,profile:"ON",conclusion:"success",checkout_verified:true}])&&eq(c.checks_per_profile,counts)&&c.ctest_passed_per_profile===18&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,{run_id:52055676011,job_id:160956803879,negative_cases_rejected:16,conclusion:"success"})&&c.previous_docs_run===52055676081,"Rev341 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_MQTT_CLOSURE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV341.json"),validate341Closure,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_mqtt/loopback_mqtt.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.candidate_receipt.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[1].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_tasks[1].consumers.pop(),x=>x.software_inventory.closed_ids.push("BIND-29"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.checks_per_profile.total++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate342Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV341.json",lp="spec/review/SOFTWARE-LOOPBACK-WEBSOCKET-REV342.json",prev=JSON.parse(read(pp).content),local=JSON.parse(read(lp).content),policy=JSON.parse(read("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json").content);
 const pins={...prev.source_blobs,...local.new_source_blobs};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===119,"Rev342 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("78a2872397c1b03b0416c485b2104c29bb42b7c8",p)===s,"Rev342 source "+p);
 req(v.schema_version===1&&v.revision===342&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="78a2872397c1b03b0416c485b2104c29bb42b7c8"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha})&&eq(v.candidate_receipt,{path:lp,blob_sha:read(lp).sha}),"Rev342 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-31","BIND-59","BIND-29","BIND-57","BIND-24"]),"Rev342 tasks");
 for(const t of v.software_tasks){const q=policy.software_rows.find(x=>x.id===t.id);req(q&&t.port===q.port&&t.provider===q.provider&&eq(t.consumers,q.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),q.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev342 scope "+t.id);}
 const ids=[...prev.software_inventory.closed_ids,...v.software_tasks.map(x=>x.id)];req(new Set(ids).size===ids.length&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:24,remaining:1})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev342 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev342 acceptance");
 const c=v.ci,counts={"loopback_websocket":50,"loopback_mqtt":39,"snapmaker_status":187,"loopback_http_get":35,"bambu_report":194,"prusalink":211,"moonraker":234,"loopback_http":29,"api_wire":1739,"config_api":47,"wifi_setup":70,"signed_api":1354,"authentication":139,"api":771,"advisory":679,"protocol":586,"http":113,"transport":165,"network":30,"total":6672};
 req(c.run_id===52056142186&&eq(c.jobs,[{id:160958296723,profile:"OFF",conclusion:"success",checkout_verified:true},{id:160958296879,profile:"ON",conclusion:"success",checkout_verified:true}])&&eq(c.checks_per_profile,counts)&&c.ctest_passed_per_profile===19&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,local.previous_guard)&&c.previous_docs_run===local.previous_docs_run,"Rev342 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_TRANSPORT_API_CLOSURE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV342.json"),validate342Closure,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_websocket/loopback_websocket.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.candidate_receipt.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[4].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_tasks[1].consumers.pop(),x=>x.software_inventory.closed_ids.push("BIND-14"),x=>x.software_inventory.remaining--,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.checks_per_profile.total++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));

function validate343Closure(v,read){
 const req=(b,m)=>{if(!b)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const pp="spec/review/SOFTWARE-CLOSURE-REV342.json",lp="spec/review/SOFTWARE-EXCLUSIVE-ACTUATOR-REV343.json",prev=JSON.parse(read(pp).content),local=JSON.parse(read(lp).content),policy=JSON.parse(read("spec/review/SOFTWARE-FIRST-EXECUTION-REV316.json").content);
 const pins={...prev.source_blobs,...local.new_source_blobs};
 req(eq(v.source_blobs,pins)&&Object.keys(pins).length===133,"Rev343 pins");for(const [p,s] of Object.entries(pins))req(historicalBlob("7a9e4476f74ab305c466a9e188655c691d407366",p)===s,"Rev343 source "+p);
 req(v.schema_version===1&&v.revision===343&&v.status==="SOFTWARE_WORK_PACKAGES_CLOSED_NON_ACTUATING"&&v.policy==="THM-POL-002"&&v.tested_commit==="7a9e4476f74ab305c466a9e188655c691d407366"&&eq(v.previous_closure,{path:pp,blob_sha:read(pp).sha})&&eq(v.candidate_receipt,{path:lp,blob_sha:read(lp).sha}),"Rev343 identity");
 req(eq(v.software_tasks.map(x=>x.id),["BIND-14"]),"Rev343 task");
 const t=v.software_tasks[0],q=policy.software_rows.find(x=>x.id===t.id);req(q&&t.port===q.port&&t.provider===q.provider&&eq(t.consumers,q.consumers)&&t.disposition==="SOFTWARE_DONE"&&eq(t.closure.map(x=>x.criterion),q.software_closure)&&t.closure.every(x=>x.result==="PASS")&&t.final_field_status==="DEFERRED"&&t.product_acceptance===false,"Rev343 scope");
 const ids=[...prev.software_inventory.closed_ids,t.id];req(new Set(ids).size===25&&eq([...ids].sort(),policy.software_rows.map(x=>x.id).sort())&&eq(v.software_inventory,{total:25,closed_ids:ids,closed:25,remaining:0})&&eq(v.historical_counts,prev.historical_counts)&&eq(v.historical_port_gap_rows,prev.historical_port_gap_rows)&&v.new_historical_binding_anchors===0,"Rev343 counts");
 req(v.full_product_admission===false&&v.physical_operation_authorized===false&&v.product_acceptance===false&&v.independent_acceptance===false,"Rev343 acceptance");
 const c=v.ci,counts={"exclusive_actuator":56,"existing_gate":123,"loopback_websocket":50,"loopback_mqtt":39,"snapmaker_status":187,"loopback_http_get":35,"bambu_report":194,"prusalink":211,"moonraker":234,"loopback_http":29,"api_wire":1739,"config_api":47,"wifi_setup":70,"signed_api":1354,"authentication":139,"api":771,"advisory":679,"protocol":586,"http":113,"transport":165,"network":30,"total":6851};
 req(c.run_id===52056569295&&eq(c.jobs,[{id:160959650934,profile:"OFF",conclusion:"success",checkout_verified:true},{id:160959650557,profile:"ON",conclusion:"success",checkout_verified:true}])&&eq(c.checks_per_profile,counts)&&c.ctest_passed_per_profile===21&&c.warning_and_sanitizer_error_markers===0&&eq(c.previous_guard,local.previous_guard)&&c.previous_docs_run===local.previous_docs_run,"Rev343 CI");return v.software_inventory;
}
console.log("THERMION_SOFTWARE_EXCLUSIVE_ACTUATOR_CLOSURE "+JSON.stringify(negative305(j("spec/review/SOFTWARE-CLOSURE-REV343.json"),validate343Closure,[
 x=>x.source_blobs["firmware/software_candidate/components/thm_actuator_hal/mock_actuator_backend.cpp"]="0".repeat(40),x=>x.tested_commit="0".repeat(40),x=>x.candidate_receipt.blob_sha="0".repeat(40),x=>x.software_tasks.pop(),x=>x.software_tasks[0].closure[0].result="FAIL",x=>x.software_tasks[0].final_field_status="PASS",x=>x.software_tasks[0].consumers.pop(),x=>x.software_inventory.closed_ids.push("BIND-14"),x=>x.software_inventory.remaining++,x=>x.historical_port_gap_rows.pop(),x=>x.new_historical_binding_anchors=1,x=>x.ci.checks_per_profile.total++,x=>x.ci.jobs.pop(),x=>x.full_product_admission=true,x=>x.physical_operation_authorized=true,x=>x.independent_acceptance=true
])));
