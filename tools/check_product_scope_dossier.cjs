#!/usr/bin/env node
"use strict";
// Draft selection dossier, not product or physical admission.
const fs=require("node:fs"),path=require("node:path"),crypto=require("node:crypto"),assert=require("node:assert/strict");
const {execFileSync}=require("node:child_process");
const SOURCE="5dbf724754119f6319fd4c1aefba7fe9a8c43da0",PINS={
  "spec/neutral/BEHAVIORAL-SPECIFICATION.json": "01ae56d235b3c8a1e372375cc26d1439da7c3ad3",
  "spec/review/DECISIONS.json": "692718c7921cf82e24e045fcd643fbddcadf8923",
  "spec/MODULE-GRAPH.json": "73c1686d66c85cb6f1798b738362685abee5ef8b",
  "spec/MODULE-PORTS.json": "c2a2dfb84359d285d6e76852226c88c73991fd76",
  "spec/review/WF05-EVIDENCE-INTAKE.json": "09e5c6ea6fa1b205ac53cf36ba6b8e993cc73cd2",
  "DEVELOPMENT-ROLE-POLICY.json": "893c986efcd2541ee25c9d53e5cc3a729f572296",
  "DEVELOPMENT-WORKFLOW.json": "7de78628280e58dcc38680e67f281afc73864721",
  "firmware/full_mock/dependency-reference-rev231.json": "88166aa1520a72059b1703ed62e1bba10c338bcb",
  "tools/check_modular_selection.cjs": "7fa86eea672de3fa006932c2a95cd5d26724e899",
  "tools/check_product_preflight.cjs": "955c60a83f46364690a8962d18fcb234ac8f9922"
};
const mapping={
  "CORE": {
    "decisions": [
      "D01",
      "D02",
      "D03",
      "D04",
      "D05",
      "D06",
      "D07",
      "D08",
      "D10",
      "D12",
      "D14",
      "D15",
      "D16",
      "D17"
    ],
    "modules": [
      "thm_contracts",
      "thm_platform",
      "thm_board",
      "thm_hal",
      "thm_actuator_hal",
      "thm_sensor",
      "thm_safety",
      "thm_output_gate",
      "thm_regulation",
      "thm_heater",
      "thm_fan",
      "thm_modes",
      "thm_runtime",
      "thm_config",
      "thm_storage",
      "thm_local_ui",
      "thm_update",
      "thm_diagnostics",
      "thm_app"
    ],
    "proposal": "FIRST_CORE_ADMISSION_REVIEW"
  },
  "MODES": {
    "decisions": [
      "D01",
      "D02",
      "D05",
      "D06",
      "D08"
    ],
    "modules": [
      "thm_modes",
      "thm_regulation",
      "thm_heater",
      "thm_fan",
      "thm_safety",
      "thm_output_gate"
    ],
    "proposal": "CORE_CONTRACT_REVIEW_NO_MODE_PARAMETERS"
  },
  "RADIO": {
    "decisions": [
      "D07",
      "D11",
      "D13",
      "D14",
      "D15"
    ],
    "modules": [
      "thm_wifi"
    ],
    "proposal": "SUBSEQUENT_WEB_PROFILE_REVIEW"
  },
  "WEB": {
    "decisions": [
      "D08",
      "D11",
      "D14",
      "D16"
    ],
    "modules": [
      "thm_web_ui",
      "thm_api",
      "thm_auth",
      "thm_http",
      "thm_tls",
      "thm_wifi"
    ],
    "proposal": "SUBSEQUENT_WEB_PROFILE_REVIEW"
  },
  "PRINTER-BAMBU": {
    "decisions": [
      "D08",
      "D09",
      "D11",
      "D13",
      "D14"
    ],
    "modules": [
      "thm_printer_common",
      "thm_printer_bambu"
    ],
    "proposal": "SEPARATE_PROVIDER_REVIEW"
  },
  "PRINTER-KLIPPER": {
    "decisions": [
      "D08",
      "D09",
      "D11",
      "D13",
      "D14"
    ],
    "modules": [
      "thm_printer_common",
      "thm_printer_klipper"
    ],
    "proposal": "SEPARATE_PROVIDER_REVIEW"
  },
  "PRINTER-SNAPMAKER": {
    "decisions": [
      "D08",
      "D09",
      "D11",
      "D13",
      "D14"
    ],
    "modules": [
      "thm_printer_common",
      "thm_printer_snapmaker"
    ],
    "proposal": "SEPARATE_PROVIDER_REVIEW"
  },
  "PRINTER-PRUSA": {
    "decisions": [
      "D08",
      "D09",
      "D11",
      "D13",
      "D14"
    ],
    "modules": [
      "thm_printer_common",
      "thm_printer_prusa"
    ],
    "proposal": "SEPARATE_PROVIDER_REVIEW"
  },
  "NET-TRANSPORT": {
    "decisions": [
      "D07",
      "D09",
      "D11",
      "D13",
      "D14"
    ],
    "modules": [
      "thm_wifi",
      "thm_tls",
      "thm_http",
      "thm_mqtt",
      "thm_websocket"
    ],
    "proposal": "EXPLICIT_TRANSPORT_SELECTION_REQUIRED"
  },
  "BLE": {
    "decisions": [
      "D01",
      "D07",
      "D11",
      "D13",
      "D14"
    ],
    "modules": [
      "thm_provisioning",
      "thm_auth",
      "thm_wifi"
    ],
    "proposal": "CONDITIONAL_NOT_SELECTED"
  },
  "FAN-VARIABLE": {
    "decisions": [
      "D01",
      "D02",
      "D05",
      "D06"
    ],
    "modules": [
      "thm_board",
      "thm_hal",
      "thm_actuator_hal",
      "thm_fan",
      "thm_output_gate"
    ],
    "proposal": "HARDWARE_CAPABILITY_UNKNOWN"
  },
  "AUTO-MATERIAL": {
    "decisions": [
      "D02",
      "D06",
      "D08",
      "D09",
      "D11"
    ],
    "modules": [],
    "proposal": "NOT_SELECTED"
  },
  "HA": {
    "decisions": [
      "D08",
      "D11",
      "D13",
      "D14"
    ],
    "modules": [],
    "proposal": "NOT_SELECTED"
  },
  "PEER": {
    "decisions": [
      "D01",
      "D02",
      "D08",
      "D11",
      "D13"
    ],
    "modules": [],
    "proposal": "FUTURE_NOT_ADMITTED"
  },
  "SAFETY-MCU": {
    "decisions": [
      "D01",
      "D02",
      "D03",
      "D05"
    ],
    "modules": [],
    "proposal": "FUTURE_NOT_ADMITTED"
  },
  "DEVBOARD": {
    "decisions": [
      "D01",
      "D02",
      "D03",
      "D07",
      "D12"
    ],
    "modules": [],
    "proposal": "SEPARATE_HIL_PROFILE_NOT_SELECTED"
  },
  "OTA-USB": {
    "decisions": [
      "D07",
      "D10",
      "D11",
      "D12",
      "D14",
      "D17"
    ],
    "modules": [
      "thm_update",
      "thm_storage",
      "thm_config",
      "thm_app"
    ],
    "proposal": "CORE_MAINTENANCE_CONTRACT_ONLY"
  },
  "POST-PRINT-HEAT": {
    "decisions": [
      "D02",
      "D05",
      "D06",
      "D08",
      "D09"
    ],
    "modules": [],
    "proposal": "NOT_SELECTED"
  }
};
const profiles=[
  {
    "id": "CORE-FIRST",
    "features": [],
    "printer_transports": {},
    "purpose": "First offline core review candidate; no product admission or physical operation."
  },
  {
    "id": "WEB-NEXT",
    "features": [
      "wifi",
      "tls",
      "http",
      "auth",
      "api",
      "web_ui"
    ],
    "printer_transports": {},
    "purpose": "Subsequent planned web/radio review candidate; no owner-approved transport or feature selection."
  }
];
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function build(input,live,issues,projectSelection,buildReport){
 const n=input["spec/neutral/BEHAVIORAL-SPECIFICATION.json"],review=input["spec/review/DECISIONS.json"],g=input["spec/MODULE-GRAPH.json"],p=input["spec/MODULE-PORTS.json"],hw=input["spec/review/WF05-EVIDENCE-INTAKE.json"],policy=input["DEVELOPMENT-ROLE-POLICY.json"],w=input["DEVELOPMENT-WORKFLOW.json"],d=input["firmware/full_mock/dependency-reference-rev231.json"];
 req(n.status==="DRAFT_FOR_INDEPENDENT_REVIEW"&&n.implementation_admitted===false&&n.physical_operation_authorized===false,"neutral scope");
 req(policy.id==="THM-POL-001"&&policy.full_product_admission===false&&policy.physical_operation_authorized===false&&policy.independently_staffed_clean_room===false,"policy scope");
 req(review.status==="PENDING_INDEPENDENT_REVIEW"&&review.decision_count===249&&review.decisions.length===249&&review.admission.approved===false&&review.admission.physical_authorization===false&&review.admission.review_receipt===null&&review.admission.approved_subset===null,"review admission");
 const index=new Map(review.decisions.map(x=>[x.type+":"+x.id,x]));
 req(index.size===249&&review.decisions.every(x=>x.disposition==="PENDING_INDEPENDENT_REVIEW"&&x.rationale===null&&x.evidence===null),"review decision drift");
 req(n.features.length===18&&new Set(n.features.map(x=>x.id)).size===18&&Object.keys(mapping).length===18&&n.decisions.length===17&&new Set(n.decisions.map(x=>x.id)).size===17,"neutral inventory");
 req(hw.status==="DESK_PREPARATION_ONLY"&&hw.physical_operation_authorized===false&&hw.product_tasks_closed===0&&hw.tasks.length===9&&hw.tasks.every(x=>x.status==="AWAITING_QUALIFIED_EVIDENCE"&&x.actual_evidence===null)&&hw.identity_fields.every(x=>x.value===null),"hardware intake drift");
 const wf5=w.phases.find(x=>x.id==="WF-05");req(wf5&&JSON.stringify([...wf5.tasks].sort())===JSON.stringify(hw.tasks.map(x=>x.task).sort()),"WF05 route");
 const ids=new Set(g.modules.map(x=>x.id)),decisions=new Set(n.decisions.map(x=>x.id));
 const featureRows=n.features.map(x=>{
  const r=mapping[x.id],q=index.get("FEATURE:"+x.id);
  req(r&&q&&q.related.length===1&&q.related[0]===x.disposition,"feature review route "+x.id);
  req(r.decisions.every(i=>decisions.has(i))&&r.modules.every(i=>ids.has(i)),"feature dependency "+x.id);
  return {id:x.id,capability:x.capability,neutral_disposition:x.disposition,condition:x.condition,review_disposition:q.disposition,proposal:r.proposal,decision_routes:r.decisions,module_candidates:r.modules,selected_for_product:null,admitted:false};
 });
 const decisionRows=n.decisions.map(x=>{
  const q=index.get("OPEN_DECISION:"+x.id);
  req(x.status==="OPEN"&&q&&q.related.length===1&&q.related[0]===x.stage,"decision review route "+x.id);
  return {...x,review_disposition:q.disposition,feature_routes:featureRows.filter(f=>f.decision_routes.includes(x.id)).map(f=>f.id),actual_evidence:null};
 });
 const projections=profiles.map(x=>{
  const selection={status:"DESIGN_ONLY",deployment_authorized:false,features:x.features,printer_transports:x.printer_transports};
  const r=projectSelection(g,p,selection);req(r.errors.length===0,"projection "+x.id);
  return {id:x.id,purpose:x.purpose,selection,stats:r.stats,modules:r.enabled,ports:r.ports.map(v=>v.id),product_admitted:false};
 });
 req(projections[0].stats.modules===19&&projections[1].stats.modules===25&&projections[0].modules.every(id=>projections[1].modules.includes(id)),"profile inventory");
 const pre=buildReport(g,w,live,d,{errors:[],enabled:projections[0].modules},issues);
 const moduleRows=pre.rows.map(x=>{req(index.has("MODULE:"+x.module),"module review route");return {...x,review_disposition:index.get("MODULE:"+x.module).disposition,feature_routes:featureRows.filter(f=>f.module_candidates.includes(x.module)).map(f=>f.id),product_provider_identity:null};});
 return {schema_version:1,scope:"WF15_WF16_UNADMITTED_SCOPE_DOSSIER_ONLY",status:"BLOCKED_NOT_ADMITTED",proposal_priority:["CORE-FIRST","WEB-NEXT"],source_commit:SOURCE,source_blobs:PINS,features:featureRows,open_decisions:decisionRows,design_projections:projections,module_rows:moduleRows,hardware_tasks:hw.tasks.map(x=>({task:x.task,decisions:x.decisions,status:x.status,actual_evidence:null})),physical_gates:pre.blockers.physical_gates,independent_decisions_pending:249,product_feature_manifest:null,product_build_authorized:false,physical_operation_authorized:false,independent_review:false,optimization:{completed:8,total:16},product_tasks_closed:0};
}
function main(){
 const root=path.join(__dirname,".."),read=p=>fs.readFileSync(path.join(root,p)),json=p=>JSON.parse(read(p));
 const input={};
 for(const [p,expected] of Object.entries(PINS)){
  // The role policy has a later, explicitly owner-authorized additive
  // directive. Preserve the dossier's historical identity and inspect
  // both trees: no general live-pin exception or acceptance promotion.
  const raw=p==="DEVELOPMENT-ROLE-POLICY.json"?
    execFileSync("git",["show",SOURCE+":"+p],{cwd:root}):read(p);
  const actual=crypto.createHash("sha1").update(Buffer.from("blob "+raw.length+"\0")).update(raw).digest("hex");
  req(actual===expected,"pinned source drift "+p);
  if(p==="DEVELOPMENT-ROLE-POLICY.json"){
   const historic=JSON.parse(raw),live=JSON.parse(read(p));
   const overlay={
    owner_directive_addendum:"OWNER-DIRECTIVE-SOLE-AGENT-2026-12-29.json",
    successor_authority:"SINGLE_ACCOUNTABLE_END_TO_END_THERMION_PROJECT_AGENT",
    second_agent_required_for_ordinary_work:false,previous_agent_approval_required:false,
    routine_owner_confirmation_required:false,firmware_flash_authorized:false,
    product_acceptance:false,release_authorized:false
   };
   assert.deepEqual(live,{...historic,...overlay},"role policy live overlay drift");
   const directive=json(overlay.owner_directive_addendum);
   req(directive.successor_role===overlay.successor_authority&&directive.self_sufficient===true&&
      directive.physical_operation_authorized===false&&directive.firmware_flash_authorized===false&&
      directive.product_acceptance===false&&directive.release_authorized===false&&
      directive.reference_implementation_copy_or_adaptation===false&&
      directive.independent_certification_may_be_self_asserted===false,"sole-agent directive scope");
  }
  if(p.endsWith(".json"))input[p]=JSON.parse(raw);
 }
 const {projectSelection}=require("./check_modular_selection.cjs"),{buildReport}=require("./check_product_preflight.cjs");
 const live=json("CURRENT-PROJECT.json"),issues=read("research/open-issues.md").toString("utf8");
 const run=x=>build(x,live,issues,projectSelection,buildReport);
 const result=run(input);
 assert.deepEqual(result,json("PRODUCT-SCOPE-DOSSIER.json"));
 const bad=[
  x=>x["spec/neutral/BEHAVIORAL-SPECIFICATION.json"].features.pop(),
  x=>x["spec/neutral/BEHAVIORAL-SPECIFICATION.json"].features[0].disposition="SELECTED",
  x=>x["spec/neutral/BEHAVIORAL-SPECIFICATION.json"].decisions[0].status="CLOSED",
  x=>x["spec/review/DECISIONS.json"].admission.approved=true,
  x=>x["spec/review/DECISIONS.json"].decisions[0].disposition="APPROVED",
  x=>x["spec/review/DECISIONS.json"].decisions[0].evidence="invented",
  x=>x["DEVELOPMENT-ROLE-POLICY.json"].full_product_admission=true,
  x=>x["spec/review/WF05-EVIDENCE-INTAKE.json"].tasks[0].actual_evidence="invented",
  x=>x["spec/review/WF05-EVIDENCE-INTAKE.json"].identity_fields[0].value="guessed",
  x=>x["DEVELOPMENT-WORKFLOW.json"].phases.find(x=>x.id==="WF-05").tasks.pop()
 ];
 for(const mutate of bad){const x=JSON.parse(JSON.stringify(input));mutate(x);assert.throws(()=>run(x));}
 console.log("THERMION_PRODUCT_SCOPE_DOSSIER "+JSON.stringify({features:result.features.length,open_decisions:result.open_decisions.length,modules:result.module_rows.length,hardware_tasks:result.hardware_tasks.length,design_projections:result.design_projections.map(x=>({id:x.id,...x.stats})),negative_cases_rejected:bad.length,product_admitted:false}));
}
if(require.main===module)main();
module.exports={build};
