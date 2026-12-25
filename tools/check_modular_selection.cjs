#!/usr/bin/env node
"use strict";
// Original design-only projection tool; not a firmware configuration generator.
function projectSelection(g,p,s){
 const errors=[],err=x=>errors.push(x);const N=x=>"thm_"+x;const names=["wifi","tls","http","mqtt","websocket","auth","api","provisioning","web_ui","printer_bambu","printer_klipper","printer_snapmaker","printer_prusa"];
 const printers={printer_bambu:["http","mqtt"],printer_klipper:["http","websocket"],printer_snapmaker:["http","websocket"],printer_prusa:["http"]};
 const requiredCore=["contracts","platform","board","hal","actuator_hal","sensor","safety","output_gate","regulation","heater","fan","modes","runtime","config","storage","local_ui","update","diagnostics","app"].map(N);
 const validList=x=>Array.isArray(x)&&x.every(y=>typeof y==="string")&&new Set(x).size===x.length;
 if(!g||!Array.isArray(g.modules)||!p||!Array.isArray(p.bindings)||!s||s.status!=="DESIGN_ONLY"||s.deployment_authorized!==false||!validList(s.features)||!s.printer_transports||Array.isArray(s.printer_transports)||typeof s.printer_transports!=="object")return {errors:["selection schema/authorization"]};
 const features=new Set(s.features);for(const f of features)if(!names.includes(f))err("unknown feature "+f);
 const has=x=>features.has(x),need=(f,d)=>{if(has(f)&&!has(d))err("missing explicit "+d+" for "+f);};
 for(const f of ["tls","http","mqtt","websocket","api","provisioning","web_ui",...Object.keys(printers)])need(f,"wifi");
 // Conservative candidate policy: do not omit trust/authorization just to save resources.
 for(const f of ["http","mqtt","websocket"])need(f,"tls");
 need("api","auth");need("api","tls");
 if(has("api")&&!["http","mqtt","websocket"].some(has))err("API transport missing");
 need("web_ui","http");need("web_ui","api");need("provisioning","auth");
 for(const k of Object.keys(s.printer_transports))if(!Object.hasOwn(printers,k)||!has(k))err("unselected printer transport "+k);
 for(const [k,allowed] of Object.entries(printers))if(has(k)){
   const selected=s.printer_transports[k];if(!validList(selected)||!selected.length){err("explicit printer transport missing "+k);continue;}
   for(const d of selected)if(!allowed.includes(d)||!has(d))err("unavailable candidate transport "+k+" "+d);
 }
 const enabled=new Set([...requiredCore,...[...features].map(N)]);
 if(Object.keys(printers).some(has))enabled.add(N("printer_common"));
 const by=new Map(g.modules.map(x=>[x.id,x]));if([...enabled].some(x=>!by.has(x)))err("missing module definition");
 const edges=new Map();
 for(const id of enabled){
  const m=by.get(id);if(!m)continue;
  let ds=[...m.public_deps,...m.private_deps,...(m.profile_private_deps?.product_candidate||[])];
  if(id===N("app"))ds.push(...[...enabled].filter(d=>![N("app"),N("contracts"),N("actuator_hal")].includes(d)));
  if(ds.some(d=>!enabled.has(d)))err("dependency unavailable "+id);
  if(new Set(ds).size!==ds.length)err("duplicate dependency "+id);
  edges.set(id,ds);
 }
 const pending=new Set(edges.keys());while(pending.size){const leaves=[...pending].filter(x=>edges.get(x).every(d=>!pending.has(d)));if(!leaves.length){err("selected graph cycle");break;}leaves.forEach(x=>pending.delete(x));}
 const rawConsumers=[...edges].filter(([id,ds])=>ds.includes(N("actuator_hal"))).map(([id])=>id);if(rawConsumers.join()!==N("output_gate"))err("raw backend isolation");
 const projected=[];
 for(const b of p.bindings){
   if(!b.profiles.includes("product_candidate")||!enabled.has(b.provider))continue;
   let consumers=b.consumers.filter(c=>enabled.has(c));
   // Candidate port table exposes possible transports, not confirmed capabilities.
   const proto={printer_http:"http",printer_mqtt:"mqtt",printer_ws:"websocket",http_session:"http",mqtt_session:"mqtt",websocket_session:"websocket"}[b.id];
   if(proto)consumers=consumers.filter(c=>!Object.hasOwn(printers,c.slice(4))||s.printer_transports[c.slice(4)]?.includes(proto));
   if(consumers.length)projected.push({id:b.id,provider:b.provider,consumers,kind:b.kind});
 }
 const ids=new Set(projected.map(b=>b.id));if(ids.size!==projected.length)err("duplicate projected port");
 const mandatory=["clock","raw_sample","raw_safety_snapshot","control_snapshot","regulation_request","heater_request","fan_request","command_intent","local_stop","authority_epoch","permit","output_request","raw_actuator","output_status","validated_config","config_storage","health_snapshot","mode_context","policy_sample","gate_config","qualified_feedback","local_input","local_indicator","fault_state","fault_restore","fault_reset_request","deadline_health","runtime_health","sensor_health","mode_status","maintenance_admission","maintenance_intent","flash_operation_lease","boot_evidence","maintenance_config","maintenance_status"];
 for(const id of mandatory)if(!ids.has(id))err("missing core runtime port "+id);
 const required={wifi:["network_status"],tls:["trust_policy","link_epoch"],http:["http_session"],mqtt:["mqtt_session"],websocket:["websocket_session"],api:["auth_decision","remote_intent","application_ingress","api_status","api_config","update_request"],provisioning:["auth_decision","wifi_setup","api_config"],auth:["credential_store"],web_ui:["application_ingress"]};
 // An unused TLS/protocol/identity provider is not forced into a product just to satisfy a directory.
 if(has("tls")&&!["http","mqtt","websocket","api"].some(has))err("unused TLS provider");
 if(has("auth")&&!["api","provisioning"].some(has))err("unused auth provider");
 // Wi-Fi status and protocol session ports may have no application consumers in a radio-only fixture.
 // Require at least one actual consumer for protocols; standalone Wi-Fi is allowed diagnostics-only.
 for(const [f,reqs] of Object.entries(required))if(has(f))for(const id of reqs)if(!ids.has(id))err("missing selected runtime port "+f+" "+id);
 for(const k of Object.keys(printers))if(has(k)){
   if(!ids.has("printer_observation_"+k.slice(8)))err("missing printer observation "+k);
   for(const proto of s.printer_transports[k]||[]){const id={http:"printer_http",mqtt:"printer_mqtt",websocket:"printer_ws"}[proto];const b=projected.find(x=>x.id===id);if(!b||!b.consumers.includes(N(k)))err("missing selected printer transport "+k+" "+proto);}
 }
 return {errors:[...new Set(errors)],stats:{modules:enabled.size,compile_edges:[...edges.values()].reduce((n,a)=>n+a.length,0),runtime_ports:projected.length,acyclic:pending.size===0},enabled:[...enabled].sort(),ports:projected,limitations:"Design projection only; actual selected provider/dialect, SDK dependencies, feature equivalence, build and deployment require independent admission."};
}
function testSelection(g,p){
 const sample=(features,printer_transports={})=>({status:"DESIGN_ONLY",deployment_authorized:false,features,printer_transports});
 const good=[
 ["offline core",sample([])],
 ["radio diagnostics",sample(["wifi"])],
 ["web management",sample(["wifi","tls","http","auth","api","web_ui"])],
 ["provisioning",sample(["wifi","auth","provisioning"])],
 ["Bambu MQTT candidate",sample(["wifi","tls","mqtt","printer_bambu"],{printer_bambu:["mqtt"]})],
 ["Klipper HTTP candidate",sample(["wifi","tls","http","printer_klipper"],{printer_klipper:["http"]})],
 ["combined providers",sample(["wifi","tls","http","mqtt","websocket","auth","api","web_ui","provisioning","printer_bambu","printer_klipper","printer_snapmaker","printer_prusa"],{printer_bambu:["http","mqtt"],printer_klipper:["http","websocket"],printer_snapmaker:["websocket"],printer_prusa:["http"]})]
 ];
 const bad=[
 ["unknown feature",sample(["imaginary"])],["duplicate feature",sample(["wifi","wifi"])],
 ["missing Wi-Fi",sample(["http","tls"])],["missing TLS",sample(["wifi","http"])],
 ["API no auth",sample(["wifi","tls","http","api"])],["API no transport",sample(["wifi","tls","auth","api"])],
 ["web no API",sample(["wifi","tls","http","web_ui"])],["provisioning no auth",sample(["wifi","provisioning"])],
 ["printer no explicit transport",sample(["wifi","tls","mqtt","printer_bambu"])],
 ["printer unselected transport",sample(["wifi","tls","http","printer_bambu"],{printer_bambu:["mqtt"]})],
 ["printer unsupported candidate port",sample(["wifi","tls","mqtt","printer_prusa"],{printer_prusa:["mqtt"]})],
 ["unselected printer record",sample(["wifi"],{printer_bambu:["http"]})],
 ["unused TLS",sample(["wifi","tls"])],["unused auth",sample(["auth"])],
 ["unused protocol",sample(["wifi","tls","mqtt"])],
 ["duplicate printer transport",sample(["wifi","tls","http","printer_bambu"],{printer_bambu:["http","http"]})],
 ["false deployment authorization",{...sample([]),deployment_authorized:true}],
 ["physical capability feature injection",sample(["actuator_hal"])],
 ["invalid transport object",{...sample([]),printer_transports:[]}],
 ["missing design status",{...sample([]),status:"ADMITTED"}]
 ];
 const positives=good.map(([name,s])=>{const r=projectSelection(g,p,s);return {name,accepted:r.errors.length===0,errors:r.errors,stats:r.stats};});
 const negatives=bad.map(([name,s])=>{const r=projectSelection(g,p,s);return {name,rejected:r.errors.length>0,errors:r.errors};});
 // Mutate the underlying graph/ports as well, not just user selections.
 const clone=x=>JSON.parse(JSON.stringify(x));const g1=clone(g);g1.modules.find(x=>x.id==="thm_regulation").private_deps.push("thm_wifi");const g2=clone(g);g2.modules.find(x=>x.id==="thm_runtime").private_deps.push("thm_actuator_hal");const p1=clone(p);p1.bindings=p1.bindings.filter(x=>x.id!=="local_stop");const p2=clone(p);p2.bindings=p2.bindings.filter(x=>x.id!=="printer_mqtt");
 for(const [name,gg,pp,ss] of [["missing selected dependency",g1,p,sample([])],["raw backend bypass",g2,p,sample([])],["missing local stop binding",g,p1,sample([])],["missing selected printer port",g,p2,good[4][1]]]){const r=projectSelection(gg,pp,ss);negatives.push({name,rejected:r.errors.length>0,errors:r.errors});}
 return {positive_cases:positives,negative_cases:negatives,passed:positives.every(x=>x.accepted)&&negatives.every(x=>x.rejected)};
}
if(require.main===module){const fs=require("node:fs"),path=require("node:path"),root=path.join(__dirname,"..","spec");const g=JSON.parse(fs.readFileSync(path.join(root,"MODULE-GRAPH.json"),"utf8")),p=JSON.parse(fs.readFileSync(path.join(root,"MODULE-PORTS.json"),"utf8"));const r=process.argv[2]?projectSelection(g,p,JSON.parse(fs.readFileSync(process.argv[2],"utf8"))):testSelection(g,p);console.log(JSON.stringify(r,null,2));if(r.passed===false||r.errors?.length)process.exitCode=1;}
module.exports={projectSelection,testSelection};
