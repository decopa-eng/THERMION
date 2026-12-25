#!/usr/bin/env node
"use strict";
// Original architecture-design validator. No firmware code or hardware operations.
function validate(m){
 const errs=[],stats={}; const err=(x)=>errs.push(x); const arr=x=>Array.isArray(x)&&x.every(y=>typeof y==="string");const uniq=x=>new Set(x).size===x.length;
 const C="thm_contracts",P="thm_platform",A="thm_actuator_hal",G="thm_output_gate",S="thm_safety",APP="thm_app";
 const required=["contracts","platform","board","hal","actuator_hal","sensor","safety","output_gate","regulation","heater","fan","modes","runtime","config","storage","wifi","tls","http","mqtt","websocket","auth","api","provisioning","printer_common","printer_bambu","printer_klipper","printer_snapmaker","printer_prusa","local_ui","web_ui","update","diagnostics","app"].map(x=>"thm_"+x);
 if(!m||m.schema_version!==1||m.revision!==2||m.status!=="DESIGN_ONLY"||m.edge_direction!=="consumer_to_provider"||!Array.isArray(m.modules)||!m.profiles||!m.policy)return {errors:["schema/status"],stats};
 if(m.policy.physical_provider!==A||m.policy.sole_actuator_consumer!==G||m.policy.sole_composition_root!==APP||m.policy.safety!==S||m.policy.physical_profile!=="product_candidate"||m.policy.product_profile_is_not_deployment_authorization!==true)err("policy invariant");
 const ids=m.modules.map(x=>x?.id);if(!uniq(ids)||ids.length!==required.length||required.some(x=>!ids.includes(x)))err("module identity/count");
 if(m.modules.some(x=>!x||typeof x.id!=="string"||typeof x.role!=="string"||!["foundation","hardware","thermal","system","network","printer","ui"].includes(x.area)||!arr(x.public_deps)||!arr(x.private_deps)))return {errors:[...errs,"module schema"],stats};
 const by=new Map(m.modules.map(x=>[x.id,x]));const get=id=>by.get(id);if(required.some(x=>!by.has(x)))return {errors:errs,stats};
 if(m.modules.filter(x=>x.composition_root===true).map(x=>x.id).join()!==APP)err("composition root");
 if(m.modules.filter(x=>x.physical_only===true).map(x=>x.id).join()!==A)err("physical provider identity");
 const profileNames=["host_mock","target_mock","product_candidate"];
 if(Object.keys(m.profiles).sort().join()!==profileNames.slice().sort().join())err("profile identities");
 for(const x of m.modules){
   const all=[...x.public_deps,...x.private_deps];
   if(!uniq(all))err("duplicate dependency "+x.id);
   if(all.some(d=>!by.has(d)||d===x.id||d===APP))err("invalid dependency "+x.id);
   if(x.public_deps.some(d=>![C,"thm_printer_common"].includes(d)))err("public provider leak "+x.id);
   if(x.id!==G&&all.includes(A))err("raw actuator access "+x.id);
   if(x.id!==APP&&x.id!==G&&all.includes(G))err("concrete gate access "+x.id);
   if(x.profile_private_deps!==undefined){
     if(x.id!==G||Object.keys(x.profile_private_deps).join()!=="product_candidate"||!arr(x.profile_private_deps.product_candidate)||x.profile_private_deps.product_candidate.join()!==A)err("conditional edge "+x.id);
   }
 }
 if(get(C).public_deps.length||get(C).private_deps.length)err("contracts not leaf");
 if(get(A).public_deps.length)err("actuator export");
 if(get(G).profile_private_deps?.product_candidate?.join()!==A)err("gate missing physical binding");
 if([...get(S).public_deps,...get(S).private_deps].some(d=>d!==C))err("safety dependency");
 if([...get("thm_regulation").public_deps,...get("thm_regulation").private_deps].some(d=>d!==C))err("regulation dependency");
 const domainPure=["thm_sensor","thm_safety","thm_regulation","thm_heater","thm_fan","thm_modes"];
 for(const id of domainPure)if([...get(id).public_deps,...get(id).private_deps].some(d=>d!==C))err("pure domain dependency "+id);
 for(const p of profileNames){
   const profile=m.profiles[p];if(!profile||!arr(profile.enabled)||!uniq(profile.enabled)||profile.entry!==APP||typeof profile.hardware_outputs!=="boolean"){err("profile schema "+p);continue;}
   const enabled=new Set(profile.enabled);
   if([...enabled].some(x=>!by.has(x))) {err("unknown enabled "+p);continue;}
   if([C,P,S,G,APP,"thm_runtime","thm_regulation","thm_sensor","thm_heater","thm_fan","thm_modes"].some(x=>!enabled.has(x)))err("missing core "+p);
   if(profile.hardware_outputs!==(p==="product_candidate")||enabled.has(A)!==(p==="product_candidate"))err("physical profile leak "+p);
   if(p==="host_mock"&&["thm_board","thm_hal",A,"thm_storage","thm_wifi"].some(x=>enabled.has(x)))err("host hardware provider "+p);
   if(p==="target_mock"&&[...enabled].some(x=>["network","printer"].includes(get(x).area)))err("target mock network provider "+p);
   if(p==="product_candidate"&&enabled.size!==required.length)err("candidate coverage");
   const edges=new Map();
   for(const id of enabled){const x=get(id);const extra=x.profile_private_deps?.[p]??[];if(!arr(extra)){err("conditional schema");continue;}const ds=[...x.public_deps,...x.private_deps,...extra];if(id===APP)ds.push(...[...enabled].filter(d=>d!==APP&&d!==A&&d!==C));if(!uniq(ds))err("expanded duplicate "+p+" "+id);if(ds.some(d=>!enabled.has(d)))err("disabled dependency "+p+" "+id);edges.set(id,ds);}
   const visiting=new Set(),done=new Set();
   function visit(id){if(visiting.has(id)){err("cycle "+p+" "+id);return;}if(done.has(id)||!edges.has(id))return;visiting.add(id);for(const d of edges.get(id))visit(d);visiting.delete(id);done.add(id);}
   for(const id of enabled)visit(id);
   const reach=(id)=>{const seen=new Set(),stack=[id];while(stack.length){const z=stack.pop();if(seen.has(z))continue;seen.add(z);stack.push(...(edges.get(z)||[]));}return seen;};
   if(reach(APP).size!==enabled.size)err("unreachable module "+p);
   for(const id of enabled){
     if(id!==APP&&id!==G&&id!==A&&reach(id).has(A))err("transitive actuator access "+p+" "+id);
     if(domainPure.includes(id)&&[...reach(id)].some(d=>d!==id&&d!==C))err("domain coupling "+p+" "+id);
     if(["network","printer","ui"].includes(get(id).area)&&[...reach(id)].some(d=>[G,S,A,"thm_hal","thm_board"].includes(d)))err("advisory plane coupling "+p+" "+id);
   }
   const consumers=[...edges].filter(([id,ds])=>ds.includes(A)).map(([id])=>id);
   if(consumers.join()!==(p==="product_candidate"?G:""))err("physical consumer "+p);
   stats[p]={nodes:enabled.size,edges:[...edges.values()].reduce((n,a)=>n+a.length,0),reachable:reach(APP).size};
 }
 return {errors:[...new Set(errs)],stats};
}
function runTests(m){
 const clone=x=>JSON.parse(JSON.stringify(x));const edit=(x,id)=>x.modules.find(y=>y.id===id);
 const tests=[
 ["duplicate module",x=>x.modules.push(clone(x.modules[0]))],
 ["missing module",x=>x.modules.pop()],
 ["unknown dependency",x=>edit(x,"thm_wifi").private_deps.push("unknown")],
 ["self dependency",x=>edit(x,"thm_wifi").private_deps.push("thm_wifi")],
 ["duplicate dependency",x=>edit(x,"thm_wifi").private_deps.push("thm_platform")],
 ["direct cycle",x=>{edit(x,"thm_http").private_deps.push("thm_mqtt");edit(x,"thm_mqtt").private_deps.push("thm_http");}],
 ["indirect cycle",x=>{edit(x,"thm_http").private_deps.push("thm_mqtt");edit(x,"thm_mqtt").private_deps.push("thm_websocket");edit(x,"thm_websocket").private_deps.push("thm_http");}],
 ["consumer depends on composition root",x=>edit(x,"thm_sensor").private_deps.push("thm_app")],
 ["second root",x=>edit(x,"thm_runtime").composition_root=true],
 ["public platform leakage",x=>edit(x,"thm_wifi").public_deps.push("thm_platform")],
 ["public actuator leakage",x=>edit(x,"thm_actuator_hal").public_deps.push("thm_contracts")],
 ["direct network actuation",x=>edit(x,"thm_mqtt").private_deps.push("thm_actuator_hal")],
 ["transitive network actuation",x=>{edit(x,"thm_mqtt").private_deps.push("thm_http");edit(x,"thm_http").private_deps.push("thm_actuator_hal");}],
 ["raw gate from UI",x=>edit(x,"thm_web_ui").private_deps.push("thm_output_gate")],
 ["safety depends on PID",x=>edit(x,"thm_safety").private_deps.push("thm_regulation")],
 ["safety depends on network",x=>edit(x,"thm_safety").private_deps.push("thm_wifi")],
 ["PID depends on HAL",x=>edit(x,"thm_regulation").private_deps.push("thm_hal")],
 ["contracts depend on provider",x=>edit(x,"thm_contracts").private_deps.push("thm_platform")],
 ["host physical provider",x=>x.profiles.host_mock.enabled.push("thm_actuator_hal")],
 ["mock physical output flag",x=>x.profiles.target_mock.hardware_outputs=true],
 ["host board provider",x=>x.profiles.host_mock.enabled.push("thm_board")],
 ["target mock network provider",x=>x.profiles.target_mock.enabled.push("thm_wifi")],
 ["missing gate physical binding",x=>delete edit(x,"thm_output_gate").profile_private_deps],
 ["mock conditional raw edge",x=>edit(x,"thm_output_gate").profile_private_deps.target_mock=["thm_actuator_hal"]],
 ["candidate missing dependency",x=>x.profiles.product_candidate.enabled=x.profiles.product_candidate.enabled.filter(y=>y!=="thm_platform")],
 ["duplicate profile module",x=>x.profiles.host_mock.enabled.push("thm_app")],
 ["missing safety in mock",x=>x.profiles.host_mock.enabled=x.profiles.host_mock.enabled.filter(y=>y!=="thm_safety")],
 ["policy waiver",x=>x.policy.product_profile_is_not_deployment_authorization=false],
 ["unknown module profile",x=>x.profiles.product_candidate.enabled.push("thm_unknown")],
 ["mislabel raw physical provider",x=>edit(x,"thm_actuator_hal").physical_only=false],
 ["invalid schema version",x=>x.schema_version=999]
 ];
 const baseline=validate(m);const outcomes=tests.map(([name,mutate])=>{const x=clone(m);mutate(x);const r=validate(x);return {name,rejected:r.errors.length>0,errors:r.errors.slice(0,3)};});
 return {baseline,negative_cases:outcomes,passed:baseline.errors.length===0&&outcomes.every(x=>x.rejected)};
}
if (require.main === module) {
 const fs=require("node:fs"),path=require("node:path");
 const file=process.argv[2] || path.join(__dirname,"..","spec","MODULE-GRAPH.json");
 const result=runTests(JSON.parse(fs.readFileSync(file,"utf8")));
 console.log(JSON.stringify(result,null,2));
 if(!result.passed)process.exitCode=1;
}
module.exports={validate,runTests};
