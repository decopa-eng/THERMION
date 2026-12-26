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
