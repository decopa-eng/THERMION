#!/usr/bin/env node
"use strict";
// Offline intake inventory only. This tool never grants build or physical admission.
const fs=require("node:fs"),path=require("node:path"),assert=require("node:assert/strict");
const {projectSelection}=require("./check_modular_selection.cjs");
const groups={
  "thm_printer_common": "printer_mock",
  "thm_printer_bambu": "printer_mock",
  "thm_printer_klipper": "printer_mock",
  "thm_printer_snapmaker": "printer_mock",
  "thm_printer_prusa": "printer_mock",
  "thm_update": "update_mock",
  "thm_web_ui": "web_ui"
};
const missing={
  "thm_contracts": "Freeze reviewed product contracts and versioned feature manifest.",
  "thm_platform": "Admit actual clock/scheduler and bounded platform services; measure timebase and task behavior.",
  "thm_board": "Qualified board identity, resource reservation, active/reset levels and independent protection evidence (WF-05/16).",
  "thm_hal": "Qualified acquisition/feedback and non-actuating I/O contracts; no guessed pins or calibration.",
  "thm_actuator_hal": "Physical-only backend excluded; requires independent qualification and explicit admission, no implementation here.",
  "thm_sensor": "Qualified acquisition/calibration and stale/fault handling; mock samples are not live evidence.",
  "thm_safety": "Independent protection, feedback, fault restore and deadline qualification.",
  "thm_output_gate": "Reviewed product authority/permit boundary and independently qualified private provider; no positive mock permit.",
  "thm_regulation": "Admit verified plant/units and control policy, no inferred gains or limits.",
  "thm_heater": "Qualified heater request semantics and protective interlocks; no output testing here.",
  "thm_fan": "Qualified fan/airflow feedback and protective cooling semantics.",
  "thm_modes": "Admitted local intent, STOP and re-arm semantics with live authority.",
  "thm_runtime": "Selected product task schedule, deadline and bounded ownership evidence.",
  "thm_config": "Reviewed product schema and persistence failure/recovery behavior.",
  "thm_storage": "Qualified durable storage provider, partitions, failure/cleanup evidence; currently unavailable.",
  "thm_wifi": "Actual SDK radio lifecycle and controlled target RF/resource measurements.",
  "thm_tls": "Admitted SDK trust/credential provider and compatibility; no synthetic peer as trust proof.",
  "thm_http": "Actual admitted SDK transport and application integration.",
  "thm_mqtt": "Actual admitted SDK session/delivery provider and workload evidence.",
  "thm_websocket": "Actual admitted transport/parser and service compatibility.",
  "thm_auth": "Admitted identity, credential persistence and authorization boundary.",
  "thm_api": "Reviewed product API contract and actual authorized ingress integration.",
  "thm_provisioning": "Feature decision and actual authorized provisioning provider if selected; no linked fixture.",
  "thm_printer_common": "Provider-neutral observation contracts and selected actual transport.",
  "thm_printer_bambu": "Explicit feature/dialect and actual compatibility, no fixture-derived provider admission.",
  "thm_printer_klipper": "Explicit feature/dialect and actual compatibility, no fixture-derived provider admission.",
  "thm_printer_snapmaker": "Explicit feature/dialect and actual compatibility, no fixture-derived provider admission.",
  "thm_printer_prusa": "Explicit feature/dialect and actual compatibility, no fixture-derived provider admission.",
  "thm_local_ui": "Qualified local STOP/input/indicator binding and usability evidence.",
  "thm_web_ui": "Selected web feature/asset and actual authorized service integration.",
  "thm_update": "Qualified boot/partition/recovery, actual trust/storage/update providers and reviewed release identity.",
  "thm_diagnostics": "Admitted bounded telemetry and measurement sink; no control authority.",
  "thm_app": "Exact admitted feature set, generated composition/dependency manifest and complete product link."
};
function buildReport(g,w,m,d,projection,issues){
 const req=(ok,msg)=>{if(!ok)throw Error(msg)};
 req(g.status==="DESIGN_ONLY"&&g.modules.length===33&&new Set(g.modules.map(x=>x.id)).size===33,"architecture catalogue drift");
 req(d.scope==="BOUNDED_MOCK_RECORDED_PROJECT_INPUT_REFERENCE_ONLY"&&d.tested_commit==="3ecade9bafe1584d09d7a87dc6de8947dc9d6ea2","mock reference identity");
 req(Object.keys(d.full).length===57&&Object.keys(d.baseline).length===41,"mock unit inventory");
 req(projection.errors.length===0&&projection.enabled.length>=19&&projection.enabled.every(x=>g.profiles.product_candidate.enabled.includes(x)),"invalid design selection");
 req(m.authority.original_development_authorized===true&&m.authority.product_implementation_admitted===false&&m.authority.independent_review===false&&m.authority.physical_operation_authorized===false,"authority changed; separate review required");
 req(m.counts.optimization_evidence_completed===8&&m.counts.optimization_evidence_total===16&&m.counts.product_tasks_closed===0,"acceptance denominator or status changed; review required");
 const p0=[...issues.matchAll(/^\| (THM-OPEN-\d{3}) \| P0 \|/gm)].map(x=>x[1]);
 req(p0.length===5&&m.counts.physical_gates_open===p0.length,"physical gate inventory drift");
 const ids=new Set(g.modules.map(x=>x.id));
 req(Object.keys(missing).length===ids.size&&[...ids].every(x=>Object.hasOwn(missing,x)),"missing module action");
 const inputs=[...new Set(Object.values(d.full).flat())].sort(),sources=Object.keys(d.full).sort();
 for(const p of inputs)req(typeof p==="string"&&!p.startsWith("/")&&!p.split("/").includes(".."),"invalid recorded input");
 const selected=new Set(projection.enabled);
 const rows=g.modules.map(({id})=>{
   const direct=inputs.filter(p=>{let a=p.split("/");return ["host","network_mock","target_mock"].includes(a[0])&&a[1]==="components"&&a[2]===id});
   const units=direct.filter(p=>sources.includes(p));
   const group=groups[id]||null;
   const groupUnits=group?sources.filter(p=>p.startsWith(group+"/")):[];
   const category=direct.length?["thm_board","thm_hal","thm_storage"].includes(id)?"UNAVAILABLE_PROVIDER_MOCK":units.length?"DIRECT_MOCK_UNIT":"DIRECT_MOCK_HEADER_ONLY":groupUnits.length?"GROUPED_FIXTURE_ONLY":"NO_LINKED_EVIDENCE";
   req(!(direct.length&&groupUnits.length),"ambiguous module evidence "+id);
   return {module:id,in_design_projection:selected.has(id),category,direct_units:units,direct_input_count:direct.length,fixture_group:group,fixture_group_unit_count:groupUnits.length,product_admitted:false,next_evidence:missing[id]};
 });
 req(rows.find(x=>x.module==="thm_actuator_hal").category==="NO_LINKED_EVIDENCE","physical provider unexpectedly represented");
 const byStage=new Map(w.phases.map(x=>[x.id,x]));
 const obligations=[
 ["FW-03","WF-15","WF-16","Exact admitted feature/profile and complete matched product ELF/MAP/BIN, section/provider and partition delta."],
 ["FW-04","WF-16","WF-19","Repeat feature-equivalent admitted builds and signed/OTA fit as applicable, functional and safety regression evidence."],
 ["RAM-03","WF-17","WF-19","Authorized paired target heap capability, largest block and task high-water samples."],
 ["RAM-04","WF-17","WF-19","Simultaneous peak residency, allocation failure/recovery and deadline evidence under required scenarios."],
 ["CPU-03","WF-17","WF-19","Validated counters, instrumentation cost, useful work and target cycle/latency distributions."],
 ["CPU-04","WF-18","WF-19","Qualified control deadlines, jitter, tails, fault and stress outcomes."],
 ["WIFI-03","WF-17","WF-19","Controlled RF workload, useful delivery, throughput/loss/RTT and reconnect measurements."],
 ["WIFI-04","WF-17","WF-19","Network interruption, pressure, stale command isolation and local control continuity."]
 ].map(([id,preparation,acceptance,evidence])=>{req(byStage.has(preparation)&&byStage.has(acceptance),"workflow stage drift");return {id,status:"OPEN",preparation,acceptance,evidence}});
 return {scope:"OFFLINE_PRODUCT_PREFLIGHT_GAP_INVENTORY_ONLY",status:"BLOCKED_NOT_ADMITTED",design_selection_only:true,product_build_authorized:false,physical_operation_authorized:false,independent_review:false,product_tasks_closed:0,reference_commit:d.tested_commit,full_mock_units:sources.length,design_projection_modules:selected.size,catalogue_modules:rows.length,rows,blockers:{independent_product_admission:"WF-02/WF-16",actual_feature_selection:"WF-15",qualified_hardware_and_recovery:"WF-05/WF-16",physical_gates:p0},optimization:{completed:8,total:16,open:obligations},next:"Prepare admitted feature/profile and provider evidence dossier for WF-15/16; prepare offline matched measurement ingestion; do not flash or substitute mock evidence."};
}

function main(){
 const root=path.join(__dirname,".."),read=p=>fs.readFileSync(path.join(root,p),"utf8"),json=p=>JSON.parse(read(p));
 const g=json("spec/MODULE-GRAPH.json"),p=json("spec/MODULE-PORTS.json"),w=json("DEVELOPMENT-WORKFLOW.json"),m=json("CURRENT-PROJECT.json"),d=json("firmware/full_mock/dependency-reference-rev231.json"),issues=read("research/open-issues.md");
 const args=process.argv.slice(2);
 if(args.some(x=>!["--require-admitted"].includes(x)))throw Error("unsupported option");
 const selection={status:"DESIGN_ONLY",deployment_authorized:false,features:[],printer_transports:{}};
 const projected=projectSelection(g,p,selection);
 const report=buildReport(g,w,m,d,projected,issues);
 assert.equal(report.design_projection_modules,19);
 assert.equal(report.rows.length,33);
 assert.equal(report.optimization.open.length,8);
 const copy=x=>JSON.parse(JSON.stringify(x));
 const bad=[
  ["mock promoted",x=>x.authority.product_implementation_admitted=true],
  ["physical authority",x=>x.authority.physical_operation_authorized=true],
  ["false independence",x=>x.authority.independent_review=true],
  ["invented progress",x=>x.counts.optimization_evidence_completed++],
  ["missing gate",x=>x.counts.physical_gates_open--],
  ["invented task closure",x=>x.counts.product_tasks_closed++]
 ];
 for(const [,mutate] of bad){const x=copy(m);mutate(x);assert.throws(()=>buildReport(g,w,x,d,projected,issues));}
 const drift=copy(d);delete drift.full[Object.keys(drift.full)[0]];
 assert.throws(()=>buildReport(g,w,m,drift,projected,issues));
 assert.throws(()=>buildReport(g,w,m,d,{errors:["invalid selection"],enabled:[]},issues));
 console.log(JSON.stringify({...report,negative_cases_rejected:8},null,2));
 if(args.includes("--require-admitted"))process.exitCode=2;
}
if(require.main===module)main();
module.exports={buildReport};
