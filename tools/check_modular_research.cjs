#!/usr/bin/env node
"use strict";
// Original declarative design audit, not product code.
const expected=[
  {
    "id": "clock",
    "provider": "thm_platform",
    "consumers": [
      "thm_sensor",
      "thm_safety",
      "thm_output_gate",
      "thm_runtime",
      "thm_modes",
      "thm_diagnostics"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "service"
  },
  {
    "id": "raw_sample",
    "provider": "fixture:host_input",
    "consumers": [
      "thm_sensor"
    ],
    "profiles": [
      "host_mock"
    ],
    "kind": "observation"
  },
  {
    "id": "raw_sample",
    "provider": "thm_hal",
    "consumers": [
      "thm_sensor"
    ],
    "profiles": [
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "raw_safety_snapshot",
    "provider": "thm_sensor",
    "consumers": [
      "thm_safety"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "control_snapshot",
    "provider": "thm_sensor",
    "consumers": [
      "thm_regulation",
      "thm_runtime"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "regulation_request",
    "provider": "thm_regulation",
    "consumers": [
      "thm_runtime"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "request"
  },
  {
    "id": "heater_request",
    "provider": "thm_heater",
    "consumers": [
      "thm_runtime"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "request"
  },
  {
    "id": "fan_request",
    "provider": "thm_fan",
    "consumers": [
      "thm_runtime"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "request"
  },
  {
    "id": "command_intent",
    "provider": "thm_modes",
    "consumers": [
      "thm_local_ui"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "authority"
  },
  {
    "id": "local_stop",
    "provider": "thm_modes",
    "consumers": [
      "thm_local_ui"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "authority"
  },
  {
    "id": "authority_epoch",
    "provider": "thm_modes",
    "consumers": [
      "thm_safety",
      "thm_output_gate",
      "thm_runtime"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "authority"
  },
  {
    "id": "permit",
    "provider": "thm_safety",
    "consumers": [
      "thm_output_gate"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "authority"
  },
  {
    "id": "output_request",
    "provider": "thm_output_gate",
    "consumers": [
      "thm_runtime"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "request"
  },
  {
    "id": "raw_actuator",
    "provider": "thm_actuator_hal",
    "consumers": [
      "thm_output_gate"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "private_capability"
  },
  {
    "id": "output_status",
    "provider": "thm_output_gate",
    "consumers": [
      "thm_safety",
      "thm_runtime",
      "thm_diagnostics"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "validated_config",
    "provider": "thm_config",
    "consumers": [
      "thm_sensor",
      "thm_safety",
      "thm_regulation",
      "thm_heater",
      "thm_fan",
      "thm_modes",
      "thm_runtime"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "config_storage",
    "provider": "fixture:host_storage",
    "consumers": [
      "thm_config"
    ],
    "profiles": [
      "host_mock"
    ],
    "kind": "service"
  },
  {
    "id": "config_storage",
    "provider": "thm_storage",
    "consumers": [
      "thm_config"
    ],
    "profiles": [
      "target_mock",
      "product_candidate"
    ],
    "kind": "service"
  },
  {
    "id": "health_snapshot",
    "provider": "thm_diagnostics",
    "consumers": [
      "thm_local_ui"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "network_status",
    "provider": "thm_wifi",
    "consumers": [
      "thm_api",
      "thm_provisioning",
      "thm_diagnostics"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "trust_policy",
    "provider": "thm_tls",
    "consumers": [
      "thm_http",
      "thm_mqtt",
      "thm_websocket"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "service"
  },
  {
    "id": "auth_decision",
    "provider": "thm_auth",
    "consumers": [
      "thm_api",
      "thm_provisioning"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "authority"
  },
  {
    "id": "remote_intent",
    "provider": "thm_modes",
    "consumers": [
      "thm_api"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "authority"
  },
  {
    "id": "application_ingress",
    "provider": "thm_api",
    "consumers": [
      "thm_http",
      "thm_mqtt",
      "thm_websocket",
      "thm_web_ui"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "service"
  },
  {
    "id": "api_status",
    "provider": "thm_diagnostics",
    "consumers": [
      "thm_api"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "api_config",
    "provider": "thm_config",
    "consumers": [
      "thm_api",
      "thm_provisioning"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "service"
  },
  {
    "id": "wifi_setup",
    "provider": "thm_wifi",
    "consumers": [
      "thm_provisioning"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "service"
  },
  {
    "id": "credential_store",
    "provider": "thm_storage",
    "consumers": [
      "thm_auth"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "service"
  },
  {
    "id": "printer_http",
    "provider": "thm_http",
    "consumers": [
      "thm_printer_bambu",
      "thm_printer_klipper",
      "thm_printer_snapmaker",
      "thm_printer_prusa"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "service"
  },
  {
    "id": "printer_mqtt",
    "provider": "thm_mqtt",
    "consumers": [
      "thm_printer_bambu"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "service"
  },
  {
    "id": "printer_ws",
    "provider": "thm_websocket",
    "consumers": [
      "thm_printer_klipper",
      "thm_printer_snapmaker"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "service"
  },
  {
    "id": "printer_observation_bambu",
    "provider": "thm_printer_bambu",
    "consumers": [
      "thm_modes"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "printer_observation_klipper",
    "provider": "thm_printer_klipper",
    "consumers": [
      "thm_modes"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "printer_observation_snapmaker",
    "provider": "thm_printer_snapmaker",
    "consumers": [
      "thm_modes"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "printer_observation_prusa",
    "provider": "thm_printer_prusa",
    "consumers": [
      "thm_modes"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "maintenance_admission",
    "provider": "thm_safety",
    "consumers": [
      "thm_update"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "authority"
  },
  {
    "id": "maintenance_intent",
    "provider": "thm_modes",
    "consumers": [
      "thm_update"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "authority"
  },
  {
    "id": "flash_operation_lease",
    "provider": "thm_storage",
    "consumers": [
      "thm_update"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "service"
  },
  {
    "id": "update_request",
    "provider": "thm_update",
    "consumers": [
      "thm_api"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "service"
  },
  {
    "id": "mode_context",
    "provider": "thm_modes",
    "consumers": [
      "thm_runtime",
      "thm_regulation",
      "thm_heater",
      "thm_fan"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "policy_sample",
    "provider": "thm_sensor",
    "consumers": [
      "thm_heater",
      "thm_fan"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "gate_config",
    "provider": "thm_config",
    "consumers": [
      "thm_output_gate"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "qualified_feedback",
    "provider": "fixture:host_input",
    "consumers": [
      "thm_safety",
      "thm_output_gate"
    ],
    "profiles": [
      "host_mock"
    ],
    "kind": "observation"
  },
  {
    "id": "qualified_feedback",
    "provider": "thm_hal",
    "consumers": [
      "thm_safety",
      "thm_output_gate"
    ],
    "profiles": [
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "local_input",
    "provider": "fixture:host_input",
    "consumers": [
      "thm_local_ui"
    ],
    "profiles": [
      "host_mock"
    ],
    "kind": "observation"
  },
  {
    "id": "local_input",
    "provider": "thm_hal",
    "consumers": [
      "thm_local_ui"
    ],
    "profiles": [
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "local_indicator",
    "provider": "fixture:host_input",
    "consumers": [
      "thm_local_ui"
    ],
    "profiles": [
      "host_mock"
    ],
    "kind": "service"
  },
  {
    "id": "local_indicator",
    "provider": "thm_hal",
    "consumers": [
      "thm_local_ui"
    ],
    "profiles": [
      "target_mock",
      "product_candidate"
    ],
    "kind": "service"
  },
  {
    "id": "fault_state",
    "provider": "thm_safety",
    "consumers": [
      "thm_config",
      "thm_modes",
      "thm_runtime",
      "thm_diagnostics"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "fault_restore",
    "provider": "thm_config",
    "consumers": [
      "thm_safety"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "fault_reset_request",
    "provider": "thm_safety",
    "consumers": [
      "thm_modes"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "request"
  },
  {
    "id": "deadline_health",
    "provider": "thm_platform",
    "consumers": [
      "thm_safety"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "runtime_health",
    "provider": "thm_runtime",
    "consumers": [
      "thm_diagnostics"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "sensor_health",
    "provider": "thm_sensor",
    "consumers": [
      "thm_diagnostics"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "mode_status",
    "provider": "thm_modes",
    "consumers": [
      "thm_diagnostics"
    ],
    "profiles": [
      "host_mock",
      "target_mock",
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "link_epoch",
    "provider": "thm_wifi",
    "consumers": [
      "thm_tls",
      "thm_http",
      "thm_mqtt",
      "thm_websocket"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "http_session",
    "provider": "thm_http",
    "consumers": [
      "thm_api",
      "thm_printer_bambu",
      "thm_printer_klipper",
      "thm_printer_snapmaker",
      "thm_printer_prusa"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "mqtt_session",
    "provider": "thm_mqtt",
    "consumers": [
      "thm_api",
      "thm_printer_bambu"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "websocket_session",
    "provider": "thm_websocket",
    "consumers": [
      "thm_api",
      "thm_printer_klipper",
      "thm_printer_snapmaker"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "boot_evidence",
    "provider": "thm_platform",
    "consumers": [
      "thm_update"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "maintenance_config",
    "provider": "thm_config",
    "consumers": [
      "thm_update"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "observation"
  },
  {
    "id": "maintenance_status",
    "provider": "thm_update",
    "consumers": [
      "thm_diagnostics"
    ],
    "profiles": [
      "product_candidate"
    ],
    "kind": "observation"
  }
];
function checkResearch(g,p,l,expected){
 const errors=[],err=x=>errors.push(x),sort=x=>x.slice().sort(),same=(a,b)=>Array.isArray(a)&&a.every(x=>typeof x==="string")&&new Set(a).size===a.length&&JSON.stringify(sort(a))===JSON.stringify(sort(b));
 if(!g||!Array.isArray(g.modules)||!g.profiles||!p||!Array.isArray(p.bindings)||!l||l.schema_version!==1||l.status!=="DESIGN_ONLY")return {errors:["schema"]};
 const ids=new Set(g.modules.map(m=>m.id)),actual=new Map(),reference=new Map();
 for(const b of expected)for(const pr of b.profiles)reference.set(pr+":"+b.id,b);
 for(const b of p.bindings){
  if(!b||typeof b.id!=="string"||typeof b.provider!=="string"||!Array.isArray(b.profiles)||!Array.isArray(b.consumers)||typeof b.contract!=="string"||!b.contract.trim()||new Set(b.profiles).size!==b.profiles.length||!b.profiles.length){err("binding schema");continue;}
  for(const pr of b.profiles){
   const key=pr+":"+b.id,ref=reference.get(key);if(actual.has(key))err("duplicate "+key);actual.set(key,b);
   if(!ref||b.provider!==ref.provider||b.kind!==ref.kind||!same(b.consumers,ref.consumers))err("unreviewed endpoint "+key);
   const en=g.profiles[pr]?.enabled;if(!en||b.consumers.some(c=>!en.includes(c))||(!b.provider.startsWith("fixture:")&&!en.includes(b.provider)))err("profile endpoint "+key);
  }
 }
 for(const key of reference.keys())if(!actual.has(key))err("missing endpoint "+key);
 const domains=Array.from({length:25},(_,i)=>"AC"+String(i+1).padStart(2,"0")),principles=Array.from({length:10},(_,i)=>"A01-ORTAK-"+String(i+1).padStart(2,"0"));
 const metrics=["FW-03","FW-04","RAM-03","RAM-04","CPU-03","CPU-04","WIFI-03","WIFI-04"];
 for(const [list,want,status] of [[l.acceptance,domains,"PRODUCT_OPEN"],[l.provider_principles,principles,"PRODUCT_OPEN"],[l.optimization,metrics,"OPEN"]]){
  if(!Array.isArray(list)||!same(list.map(x=>x?.id),want)){err("coverage identity");continue;}
  for(const r of list){if(r.status!==status||typeof r.obligation!=="string"||!r.obligation.trim())err("invalid acceptance "+r.id);
   if(status==="PRODUCT_OPEN"&&(!Array.isArray(r.modules)||!r.modules.length||r.modules.some(x=>!ids.has(x))))err("unknown coverage module "+r.id);
   if(r.id.startsWith("AC")&&(!r.evidence||typeof r.evidence!=="string"))err("missing evidence obligation "+r.id);}
 }
 return {errors:[...new Set(errors)],stats:{endpoint_bindings:actual.size,records:p.bindings.length,acceptance_domains:l.acceptance?.length,provider_principles:l.provider_principles?.length,optimization_receipts:l.optimization?.length}};
}
function runResearch(g,p,l,expected){
 const clone=x=>JSON.parse(JSON.stringify(x)),f=(p,id,provider)=>p.bindings.find(x=>x.id===id&&(!provider||x.provider===provider));
 const tests=[
 ["missing mode context",(p,l)=>p.bindings=p.bindings.filter(x=>x.id!=="mode_context")],
 ["heater lacks sample",(p,l)=>f(p,"policy_sample").consumers=["thm_fan"]],
 ["gate config missing",(p,l)=>p.bindings=p.bindings.filter(x=>x.id!=="gate_config")],
 ["command mirror as feedback",(p,l)=>f(p,"qualified_feedback","thm_hal").provider="thm_output_gate"],
 ["physical feedback in host",(p,l)=>f(p,"qualified_feedback","thm_hal").profiles.push("host_mock")],
 ["missing independent safety sample",(p,l)=>p.bindings=p.bindings.filter(x=>x.id!=="raw_safety_snapshot")],
 ["local input via HTTP",(p,l)=>f(p,"local_input","thm_hal").provider="thm_http"],
 ["local indicator raw actuator",(p,l)=>f(p,"local_indicator","thm_hal").provider="thm_actuator_hal"],
 ["fault state bypass persistence",(p,l)=>f(p,"fault_state").consumers=f(p,"fault_state").consumers.filter(x=>x!=="thm_config")],
 ["restore fault from network",(p,l)=>f(p,"fault_restore").provider="thm_api"],
 ["fault reset bypass safety",(p,l)=>f(p,"fault_reset_request").provider="thm_modes"],
 ["runtime heartbeat replaces deadline source",(p,l)=>f(p,"deadline_health").provider="thm_runtime"],
 ["missing sensor diagnostics",(p,l)=>p.bindings=p.bindings.filter(x=>x.id!=="sensor_health")],
 ["missing link epoch",(p,l)=>p.bindings=p.bindings.filter(x=>x.id!=="link_epoch")],
 ["MQTT session consumer missing",(p,l)=>f(p,"mqtt_session").consumers=["thm_api"]],
 ["unknown extra port",(p,l)=>p.bindings.push({...clone(f(p,"mode_context")),id:"unreviewed"})],
 ["duplicate profile endpoint",(p,l)=>p.bindings.push(clone(f(p,"mode_context")))],
 ["boot evidence replaced with network",(p,l)=>f(p,"boot_evidence").provider="thm_http"],
 ["maintenance config absent",(p,l)=>p.bindings=p.bindings.filter(x=>x.id!=="maintenance_config")],
 ["maintenance status to raw actuator",(p,l)=>f(p,"maintenance_status").consumers=["thm_actuator_hal"]],
 ["missing AC domain",(p,l)=>l.acceptance.pop()],
 ["falsely closed physical AC",(p,l)=>l.acceptance[1].status="PASS"],
 ["invalid AC module",(p,l)=>l.acceptance[0].modules=["thm_unknown"]],
 ["missing printer principle",(p,l)=>l.provider_principles.pop()],
 ["false optimization closure",(p,l)=>l.optimization[0].status="COMPLETE"],
 ["missing optimization receipt",(p,l)=>l.optimization.pop()],
 ["missing requirement evidence",(p,l)=>delete l.acceptance[0].evidence],
 ["empty port contract",(p,l)=>f(p,"permit").contract=""],
 ["bad extra profile",(p,l)=>f(p,"boot_evidence").profiles.push("target_mock")]
 ];
 const base=checkResearch(g,p,l,expected),cases=tests.map(([name,mut])=>{const a=clone(p),b=clone(l);mut(a,b);const r=checkResearch(g,a,b,expected);return {name,rejected:r.errors.length>0,errors:r.errors.slice(0,3)};});
 return {baseline:base,negative_cases:cases,passed:base.errors.length===0&&cases.every(x=>x.rejected)};
}
if(require.main===module){const fs=require("node:fs"),path=require("node:path"),root=path.join(__dirname,"..","spec");const read=(n,i)=>JSON.parse(fs.readFileSync(process.argv[i]||path.join(root,n),"utf8"));const r=runResearch(read("MODULE-GRAPH.json",2),read("MODULE-PORTS.json",3),read("MODULAR-RESEARCH-CROSSWALK.json",4),expected);console.log(JSON.stringify(r,null,2));if(!r.passed)process.exitCode=1;}
module.exports={checkResearch,runResearch,expected};
