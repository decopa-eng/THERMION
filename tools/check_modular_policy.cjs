#!/usr/bin/env node
"use strict";
// Revision-specific guard. A legitimate architecture change requires an explicit review
// of both the proposed manifests and this guard. It is not a firmware source checker.
function validateRevisionPolicy(g,p){
 const errors=[];const e=x=>errors.push(x);const n=x=>"thm_"+x;
 const simple=["sensor","safety","regulation","heater","fan","modes","config","auth","api","printer_common","local_ui","web_ui","diagnostics"];
 const platform=["runtime","storage","wifi","tls","http","mqtt","websocket","provisioning","update"];
 const printer=["bambu","klipper","snapmaker","prusa"].map(x=>"printer_"+x);
 const rules=new Map();const set=(id,pub,priv,area)=>rules.set(n(id),{public_deps:pub.map(n),private_deps:priv.map(n),area});
 set("contracts",[],[],"foundation");set("platform",["contracts"],[],"foundation");
 set("board",["contracts"],["platform"],"hardware");set("hal",["contracts"],["platform","board"],"hardware");set("actuator_hal",[],["contracts","platform","board"],"hardware");
 for(const id of simple)set(id,["contracts"],[],["sensor","safety","regulation","heater","fan","modes"].includes(id)?"thermal":id==="printer_common"?"printer":["local_ui","web_ui"].includes(id)?"ui":["auth","api"].includes(id)?"network":"system");
 set("output_gate",["contracts"],[],"thermal");
 for(const id of platform)set(id,["contracts"],["platform"],id==="runtime"?"foundation":["storage","update"].includes(id)?"system":"network");
 for(const id of printer)set(id,["contracts","printer_common"],[],"printer");
 set("app",[],["contracts"],"foundation");
 const same=(a,b)=>Array.isArray(a)&&Array.isArray(b)&&a.length===b.length&&a.every(x=>typeof x==="string")&&new Set(a).size===a.length&&a.slice().sort().join("\n")===b.slice().sort().join("\n");
 if(!g||g.schema_version!==1||g.revision!==2||!Array.isArray(g.modules)||!g.profiles||!g.policy)return {errors:["graph schema"],stats:{}};
 const ids=g.modules.map(m=>m?.id);if(!same(ids,[...rules.keys()]))e("exact reviewed module inventory");
 for(const m of g.modules){
   if(!m||!rules.has(m.id)){e("unknown component");continue;}
   const r=rules.get(m.id);
   if(m.area!==r.area||!same(m.public_deps,r.public_deps)||!same(m.private_deps,r.private_deps))e("unreviewed module dependency/area "+m.id);
   if((m.physical_only===true)!==(m.id===n("actuator_hal"))||(m.composition_root===true)!==(m.id===n("app")))e("module privilege "+m.id);
   if(m.id===n("output_gate")){if(!m.profile_private_deps||Object.keys(m.profile_private_deps).join()!=="product_candidate"||!same(m.profile_private_deps.product_candidate,[n("actuator_hal")]))e("reviewed gate conditional edge");}
   else if(m.profile_private_deps!==undefined)e("unreviewed conditional edge "+m.id);
 }
 const core=[...rules].filter(([id,r])=>["foundation","thermal"].includes(r.area)||["thm_config","thm_diagnostics","thm_local_ui"].includes(id)).map(([id])=>id);
 const profiles={host_mock:core,target_mock:[...core,n("board"),n("hal"),n("storage")],product_candidate:[...rules.keys()]};
 if(!same(Object.keys(g.profiles),Object.keys(profiles)))e("profile inventory");
 for(const [id,list] of Object.entries(profiles)){const pr=g.profiles[id];if(!pr||!same(pr.enabled,list)||pr.entry!==n("app")||pr.hardware_outputs!==(id==="product_candidate"))e("unreviewed profile selection "+id);}
 if(!same(g.policy.prohibited_provider_areas,["network","printer","ui"]))e("advisory policy change");
 if(!p||!Array.isArray(p.bindings))return {errors:[...errors,"port schema"],stats:{}};
 const all=["host_mock","target_mock","product_candidate"],prod=["product_candidate"];
 const required=[];
 const req=(id,provider,consumers,pr,kind)=>required.push({id,provider:n(provider),consumers:consumers.map(n),profiles:pr,kind});
 req("clock","platform",["sensor","safety","output_gate","runtime","modes","diagnostics"],all,"service");
 req("control_snapshot","sensor",["regulation","runtime"],all,"observation");
 req("regulation_request","regulation",["runtime"],all,"request");req("heater_request","heater",["runtime"],all,"request");req("fan_request","fan",["runtime"],all,"request");
 req("validated_config","config",["sensor","safety","regulation","heater","fan","modes","runtime"],all,"observation");
 req("health_snapshot","diagnostics",["local_ui"],all,"observation");
 req("network_status","wifi",["api","provisioning","diagnostics"],prod,"observation");
 req("trust_policy","tls",["http","mqtt","websocket"],prod,"service");
 req("api_status","diagnostics",["api"],prod,"observation");req("api_config","config",["api","provisioning"],prod,"service");
 req("wifi_setup","wifi",["provisioning"],prod,"service");req("credential_store","storage",["auth"],prod,"service");
 for(const id of ["bambu","klipper","snapmaker","prusa"])req("printer_observation_"+id,"printer_"+id,["modes"],prod,"observation");
 for(const r of required){const matches=p.bindings.filter(b=>b?.id===r.id);if(matches.length!==1||matches[0].provider!==r.provider||matches[0].kind!==r.kind||!same(matches[0].consumers,r.consumers)||!same(matches[0].profiles,r.profiles))e("missing/changed essential functional port "+r.id);}
 return {errors:[...new Set(errors)],stats:{reviewed_components:rules.size,reviewed_profiles:Object.keys(profiles).length,essential_functional_ports:required.length}};
}
function testRevisionPolicy(g,p){
 const copy=x=>JSON.parse(JSON.stringify(x));const m=(x,id)=>x.modules.find(y=>y.id==="thm_"+id);const b=(x,id)=>x.bindings.find(y=>y.id===id);
 const cases=[
 ["wifi coupled to mqtt",(g,p)=>m(g,"wifi").private_deps.push("thm_mqtt")],
 ["API direct storage dependency",(g,p)=>m(g,"api").private_deps.push("thm_storage")],
 ["runtime concrete sensor dependency",(g,p)=>m(g,"runtime").private_deps.push("thm_sensor")],
 ["storage coupled to update",(g,p)=>m(g,"storage").private_deps.push("thm_update")],
 ["missing core contract dependency",(g,p)=>m(g,"regulation").public_deps=[]],
 ["unexpected printer header export",(g,p)=>m(g,"auth").public_deps.push("thm_printer_common")],
 ["area relabel bypass",(g,p)=>m(g,"mqtt").area="system"],
 ["mock profile unexpectedly broadened",(g,p)=>g.profiles.host_mock.enabled.push("thm_web_ui")],
 ["target mock missing local UI",(g,p)=>g.profiles.target_mock.enabled=g.profiles.target_mock.enabled.filter(x=>x!=="thm_local_ui")],
 ["unconditional raw gate dependency",(g,p)=>m(g,"output_gate").private_deps.push("thm_actuator_hal")],
 ["invalid null conditional edge",(g,p)=>m(g,"output_gate").profile_private_deps=null],
 ["relaxed advisory policy",(g,p)=>g.policy.prohibited_provider_areas=["network"]],
 ["missing clock",(g,p)=>p.bindings=p.bindings.filter(x=>x.id!=="clock")],
 ["missing config snapshot",(g,p)=>p.bindings=p.bindings.filter(x=>x.id!=="validated_config")],
 ["PID receives wrong input",(g,p)=>b(p,"control_snapshot").provider="thm_diagnostics"],
 ["missing heater request",(g,p)=>p.bindings=p.bindings.filter(x=>x.id!=="heater_request")],
 ["missing TLS policy",(g,p)=>p.bindings=p.bindings.filter(x=>x.id!=="trust_policy")],
 ["missing printer observation",(g,p)=>p.bindings=p.bindings.filter(x=>x.id!=="printer_observation_prusa")],
 ["missing credential store",(g,p)=>p.bindings=p.bindings.filter(x=>x.id!=="credential_store")],
 ["missing config consumer",(g,p)=>b(p,"validated_config").consumers=b(p,"validated_config").consumers.filter(x=>x!=="thm_safety")]
 ];
 const baseline=validateRevisionPolicy(g,p);const negative_cases=cases.map(([name,mut])=>{const a=copy(g),c=copy(p);mut(a,c);const r=validateRevisionPolicy(a,c);return {name,rejected:r.errors.length>0,errors:r.errors.slice(0,3)};});
 return {baseline,negative_cases,passed:!baseline.errors.length&&negative_cases.every(x=>x.rejected)};
}
if(require.main===module){
 const fs=require("node:fs"),path=require("node:path");
 const root=path.join(__dirname,"..","spec");
 const graph=JSON.parse(fs.readFileSync(process.argv[2]||path.join(root,"MODULE-GRAPH.json"),"utf8"));
 const ports=JSON.parse(fs.readFileSync(process.argv[3]||path.join(root,"MODULE-PORTS.json"),"utf8"));
 const result=testRevisionPolicy(graph,ports);console.log(JSON.stringify(result,null,2));if(!result.passed)process.exitCode=1;
}
module.exports={validateRevisionPolicy,testRevisionPolicy};
