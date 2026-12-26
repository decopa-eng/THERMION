#!/usr/bin/env node
"use strict";
// Bounded technical ledger consistency; neither CI authenticity nor product acceptance.
const fs=require("node:fs"),path=require("node:path"),crypto=require("node:crypto");
const root=path.join(__dirname,"..");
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
  const f=source(e.path);req(f.sha===e.blob_sha,"source blob drift "+e.path);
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
