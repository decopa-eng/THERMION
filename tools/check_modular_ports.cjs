#!/usr/bin/env node
"use strict";
// Original declarative runtime-port checker; no product code or hardware operations.
function validatePorts(g,p){
 const errors=[];const e=x=>errors.push(x);const A="thm_actuator_hal",G="thm_output_gate",S="thm_safety",M="thm_modes",APP="thm_app"; const profiles=["host_mock","target_mock","product_candidate"];
 const strarr=x=>Array.isArray(x)&&x.length>0&&x.every(y=>typeof y==="string"&&y.length>0)&&new Set(x).size===x.length;
 if(!g||!Array.isArray(g.modules)||!g.profiles||!p||p.schema_version!==1||p.status!=="DESIGN_ONLY"||p.direction!=="consumer_calls_or_consumes_provider"||!Array.isArray(p.bindings)||!strarr(p.profiles)||p.profiles.slice().sort().join()!==profiles.slice().sort().join())return {errors:["port schema"],stats:{}};
 const ids=new Set(g.modules.map(x=>x.id));const areas=new Map(g.modules.map(x=>[x.id,x.area]));const per=Object.fromEntries(profiles.map(x=>[x,new Map()]));const stats={};
 const allowedFixtures=new Set(["fixture:host_input","fixture:host_storage"]);
 const kinds=["service","observation","request","authority","private_capability"];
 for(const b of p.bindings){
   if(!b||typeof b.id!=="string"||!b.id||typeof b.provider!=="string"||!strarr(b.consumers)||!strarr(b.profiles)||!kinds.includes(b.kind)||typeof b.contract!=="string"||!b.contract.trim()){e("binding schema");continue;}
   if(!ids.has(b.provider)&&!allowedFixtures.has(b.provider))e("unknown provider "+b.id);
   if(b.consumers.some(x=>!ids.has(x)||x===b.provider||x===APP))e("invalid consumer "+b.id);
   if(b.provider===APP)e("app cannot publish runtime service");
   if(b.provider===A&&b.id!=="raw_actuator")e("raw capability alias "+b.id);
   if(b.kind==="private_capability"&&b.id!=="raw_actuator")e("unreviewed private capability "+b.id);
   if(b.provider===G&&b.id!=="output_request"&&b.id!=="output_status")e("gate capability alias "+b.id);
   if(b.kind==="authority"&&!(b.provider===S||b.provider===M||b.provider==="thm_auth"))e("untrusted authority "+b.id);
   for(const c of b.consumers)if(["network","printer","ui"].includes(areas.get(c))&&[A,G,S].includes(b.provider)&&!(c==="thm_update"))e("advisory privileged coupling "+b.id);
   for(const pr of b.profiles){
     if(!profiles.includes(pr)||!g.profiles[pr]||!Array.isArray(g.profiles[pr].enabled)){e("unknown profile "+b.id);continue;}
     const enabled=new Set(g.profiles[pr].enabled);
     if(!enabled.has(b.provider)&&!allowedFixtures.has(b.provider))e("disabled provider "+pr+" "+b.id);
     if(allowedFixtures.has(b.provider)&&pr!=="host_mock")e("fixture leakage "+pr+" "+b.id);
     if(b.consumers.some(x=>!enabled.has(x)))e("disabled consumer "+pr+" "+b.id);
     if(per[pr].has(b.id))e("duplicate port "+pr+" "+b.id);
     per[pr].set(b.id,b);
   }
 }
 const same=(x,y)=>x.slice().sort().join()===y.slice().sort().join();
 const rule=(pr,id,provider,consumers,kind)=>{const b=per[pr].get(id);if(!b||b.provider!==provider||!same(b.consumers,consumers)||b.kind!==kind)e("required boundary "+pr+" "+id);};
 for(const pr of profiles){
   rule(pr,"permit",S,[G],"authority");
   rule(pr,"authority_epoch",M,[S,G,"thm_runtime"],"authority");
   rule(pr,"local_stop",M,["thm_local_ui"],"authority");
   rule(pr,"command_intent",M,["thm_local_ui"],"authority");
   rule(pr,"output_request",G,["thm_runtime"],"request");
   rule(pr,"output_status",G,[S,"thm_runtime","thm_diagnostics"],"observation");
   rule(pr,"raw_safety_snapshot","thm_sensor",[S],"observation");
   rule(pr,"raw_sample",pr==="host_mock"?"fixture:host_input":"thm_hal",["thm_sensor"],"observation");
   rule(pr,"config_storage",pr==="host_mock"?"fixture:host_storage":"thm_storage",["thm_config"],"service");
   if(pr==="product_candidate"){
     rule(pr,"raw_actuator",A,[G],"private_capability");
     rule(pr,"auth_decision","thm_auth",["thm_api","thm_provisioning"],"authority");
     rule(pr,"remote_intent",M,["thm_api"],"authority");
     rule(pr,"maintenance_admission",S,["thm_update"],"authority");
     rule(pr,"maintenance_intent",M,["thm_update"],"authority");
     rule(pr,"flash_operation_lease","thm_storage",["thm_update"],"service");
     rule(pr,"update_request","thm_update",["thm_api"],"service");
     rule(pr,"application_ingress","thm_api",["thm_http","thm_mqtt","thm_websocket","thm_web_ui"],"service");
   } else if(["raw_actuator","remote_intent","maintenance_admission","maintenance_intent","flash_operation_lease","update_request","application_ingress"].some(x=>per[pr].has(x)))e("privileged product port in mock "+pr);
   const expectedAuthorities=new Set(["command_intent","local_stop","authority_epoch","permit",...(pr==="product_candidate"?["auth_decision","remote_intent","maintenance_admission","maintenance_intent"]:[])]);
   for(const b of per[pr].values())if(b.kind==="authority"&&!expectedAuthorities.has(b.id))e("unreviewed authority "+pr+" "+b.id);
   stats[pr]={bindings:per[pr].size,consumer_edges:[...per[pr].values()].reduce((n,b)=>n+b.consumers.length,0)};
 }
 return {errors:[...new Set(errors)],stats};
}
function testPorts(g,p){
 const copy=x=>JSON.parse(JSON.stringify(x));const find=(x,id)=>x.bindings.find(y=>y.id===id);const cases=[
 ["raw capability to runtime",x=>find(x,"raw_actuator").consumers.push("thm_runtime")],
 ["raw capability to app",x=>find(x,"raw_actuator").consumers.push("thm_app")],
 ["raw capability to web",x=>find(x,"raw_actuator").consumers.push("thm_web_ui")],
 ["raw capability in mock",x=>find(x,"raw_actuator").profiles.push("target_mock")],
 ["alias raw backend",x=>x.bindings.push({...copy(find(x,"raw_actuator")),id:"another_output"})],
 ["gate alias",x=>x.bindings.push({...copy(find(x,"output_request")),id:"another_gate"})],
 ["PID issues permit",x=>find(x,"permit").provider="thm_regulation"],
 ["network issues permit",x=>find(x,"permit").provider="thm_mqtt"],
 ["permit exposed to runtime",x=>find(x,"permit").consumers.push("thm_runtime")],
 ["safety input replaced by PID",x=>find(x,"raw_safety_snapshot").provider="thm_regulation"],
 ["missing authority epoch",x=>x.bindings=x.bindings.filter(y=>y.id!=="authority_epoch")],
 ["local stop through API",x=>find(x,"local_stop").provider="thm_api"],
 ["network supplies local stop",x=>find(x,"local_stop").consumers.push("thm_mqtt")],
 ["remote bypasses API",x=>find(x,"remote_intent").consumers.push("thm_mqtt")],
 ["missing maintenance admission",x=>x.bindings=x.bindings.filter(y=>y.id!=="maintenance_admission")],
 ["update bypasses flash lease",x=>x.bindings=x.bindings.filter(y=>y.id!=="flash_operation_lease")],
 ["host fixture in candidate",x=>find(x,"raw_sample").profiles.push("product_candidate")],
 ["unknown provider",x=>find(x,"clock").provider="thm_unknown"],
 ["duplicate binding",x=>x.bindings.push(copy(x.bindings[0]))],
 ["duplicate consumer",x=>find(x,"clock").consumers.push("thm_sensor")],
 ["missing product auth",x=>x.bindings=x.bindings.filter(y=>y.id!=="auth_decision")],
 ["unreviewed authority port",x=>x.bindings.push({...copy(find(x,"permit")),id:"alternate_permit"})],
 ["missing output status",x=>x.bindings=x.bindings.filter(y=>y.id!=="output_status")],
 ["invalid port schema",x=>find(x,"permit").contract=""],
 ["product command in mock",x=>find(x,"remote_intent").profiles.push("host_mock")],
 ["missing mock storage",x=>x.bindings=x.bindings.filter(y=>!(y.id==="config_storage"&&y.provider==="fixture:host_storage"))]
 ];
 const baseline=validatePorts(g,p);const outcomes=cases.map(([name,mutate])=>{const x=copy(p);mutate(x);const r=validatePorts(g,x);return {name,rejected:r.errors.length>0,errors:r.errors.slice(0,3)};});return {baseline,negative_cases:outcomes,passed:baseline.errors.length===0&&outcomes.every(x=>x.rejected)};
}
if(require.main===module){
 const fs=require("node:fs"),path=require("node:path");
 const root=path.join(__dirname,"..","spec");
 const g=JSON.parse(fs.readFileSync(process.argv[2]||path.join(root,"MODULE-GRAPH.json"),"utf8"));
 const p=JSON.parse(fs.readFileSync(process.argv[3]||path.join(root,"MODULE-PORTS.json"),"utf8"));
 const result=testPorts(g,p);console.log(JSON.stringify(result,null,2));if(!result.passed)process.exitCode=1;
}
module.exports={validatePorts,testPorts};
