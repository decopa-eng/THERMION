"use strict";
// S16: offline, closed proposed-composition evidence. Never generates CMake,
// starts a provider, registers a route, or authorizes a target/product build.
const fs=require("node:fs"),path=require("node:path"),crypto=require("node:crypto");
const {isDeepStrictEqual:same}=require("node:util");
const {validate:validateGraph}=require("./check_modular_architecture.cjs");
const {validatePorts}=require("./check_modular_ports.cjs");
const {projectSelection}=require("./check_modular_selection.cjs");
const root=path.join(__dirname,"..");
const manifestPath="spec/PROPOSED-COMPOSITION-REV735.json";
const inputPaths=["spec/MODULE-GRAPH.json","spec/MODULE-PORTS.json","spec/POST-REV724-EXECUTION-PLAN.json","PRODUCT-SCOPE-DOSSIER.json"];
const clone=structuredClone,sha=b=>crypto.createHash("sha256").update(b).digest("hex");
const canonical=x=>JSON.stringify(x,null,2)+"\n";
const check=(ok,reason)=>{if(!ok)throw Error(reason);};
const props=(x,keys)=>x&&typeof x==="object"&&!Array.isArray(x)&&same(Object.keys(x),keys);
const fixtureRoots=["firmware/host","firmware/target_mock","firmware/network_mock","firmware/printer_mock","firmware/combined_mock","firmware/extended_mock","firmware/full_mock","firmware/update_mock","firmware/sdk_wifi_probe","firmware/candidate_signed_exchange/tls_linux","tools/offline"];
const nonAdmittedRoots=["firmware/candidate_api_target","firmware/candidate_crypto_probe","firmware/candidate_signed_exchange","firmware/candidate_signed_target","firmware/candidate_sodium","firmware/candidate_target_link","firmware/software_candidate","firmware/web_ui","firmware/target"];
const selections=[
 {id:"CORE-FIRST",selection:{status:"DESIGN_ONLY",deployment_authorized:false,features:[],printer_transports:{} }},
 {id:"WEB-NEXT",selection:{status:"DESIGN_ONLY",deployment_authorized:false,features:["wifi","tls","http","auth","api","web_ui"],printer_transports:{} }}
];
function inputs(){
 const raw=inputPaths.map(f=>fs.readFileSync(path.join(root,f)));
 return {graph:JSON.parse(raw[0]),ports:JSON.parse(raw[1]),plan:JSON.parse(raw[2]),dossier:JSON.parse(raw[3]),source_inputs:inputPaths.map((f,i)=>({path:f,sha256:sha(raw[i])}))};
}
function expected(i){
 const {graph:g,ports:p,plan,dossier:d}=i,t=plan.trace_register;
 check(validateGraph(g).errors.length===0,"original graph invalid");
 check(validatePorts(g,p).errors.length===0,"original port graph invalid");
 check(g.modules.length===33&&t.modules.length===33&&p.bindings.length===62&&t.ports.length===62,"immutable 33/62 scope");
 for(const [n,b] of p.bindings.entries()){
  const r=t.ports[n];
  check(r.record===n+1&&r.id===b.id&&r.provider===b.provider&&same(r.consumers,b.consumers)&&same(r.profiles,b.profiles)&&r.product_admitted===false,"stable port record "+(n+1));
 }
 check(same(t.modules.map(m=>m.id),g.modules.map(m=>m.id))&&t.modules.every((m,n)=>m.role===g.modules[n].role&&m.actual_admitted===false),"stable module trace");
 check(t.features.length===18&&same(t.features.map(f=>f.id),d.features.map(f=>f.id))&&d.features.every((f,n)=>f.admitted===false&&f.selected_for_product===null&&t.features[n].actual_selected===null&&t.features[n].actual_admitted===false&&t.features[n].original_disposition===f.neutral_disposition),"unadmitted feature trace");
 check(d.product_build_authorized===false&&d.physical_operation_authorized===false&&d.status==="BLOCKED_NOT_ADMITTED","dossier authority");
 const projection=selections.map(({id,selection})=>{
  const q=projectSelection(g,p,selection);
  check(q.errors.length===0,"invalid selection "+id);
  const dr=d.design_projections.find(x=>x.id===id);
  check(dr&&dr.product_admitted===false&&same(dr.selection,selection)&&same(dr.modules,q.enabled)&&same(dr.ports,q.ports.map(b=>b.id))&&same(dr.stats,q.stats),"dossier profile drift "+id);
  const enabled=new Set(q.enabled);
  const edges=[];
  for(const m of g.modules.filter(x=>enabled.has(x.id))){
   const ds=[...m.public_deps,...m.private_deps,...(m.profile_private_deps?.product_candidate||[])];
   if(m.id==="thm_app")ds.push(...q.enabled.filter(x=>!["thm_app","thm_contracts","thm_actuator_hal"].includes(x)));
   check(new Set(ds).size===ds.length&&ds.every(x=>enabled.has(x)),"invalid dependency "+m.id);
   for(const provider of ds)edges.push({consumer:m.id,provider});
  }
  const remaining=new Set(q.enabled);
  while(remaining.size){
   const leaves=[...remaining].filter(x=>edges.filter(e=>e.consumer===x).every(e=>!remaining.has(e.provider)));
   check(leaves.length>0,"cycle "+id);leaves.forEach(x=>remaining.delete(x));
  }
  check(edges.length===q.stats.compile_edges&&same(edges.filter(x=>x.provider==="thm_actuator_hal").map(x=>x.consumer),["thm_output_gate"]),"compile ownership "+id);
  const ports=q.ports.map(b=>{
   const matches=p.bindings.map((x,n)=>({x,n})).filter(({x})=>x.id===b.id&&x.provider===b.provider&&x.profiles.includes("product_candidate"));
   check(matches.length===1&&!b.provider.startsWith("fixture:"),"single logical owner "+b.id);
   return {record:matches[0].n+1,id:b.id,provider:b.provider,consumers:b.consumers,kind:b.kind,actual_provider:null,state:"UNAVAILABLE_NOT_ADMITTED"};
  });
  check(new Set(ports.map(x=>x.id)).size===ports.length,"duplicate port owner "+id);
  return {id,status:"PROPOSED_NOT_ADMITTED",selection,entry:"thm_app",modules:q.enabled,compile_edges:edges,ports,stats:q.stats,
   actual_provider_selection:null,production_source_units:[],registered_routes:[],test_hooks:[],physical_outputs_authorized:false,product_build_authorized:false};
 });
 const module_rows=g.modules.map(m=>{
  const proposed_in=projection.filter(q=>q.modules.includes(m.id)).map(q=>q.id);
  return {id:m.id,area:m.area,role:m.role,logical_owner:m.id,proposed_in,actual_provider:null,
   state:proposed_in.length?"REQUIRED_IN_PROPOSAL_UNAVAILABLE":"OPTIONAL_NOT_SELECTED_UNAVAILABLE",production_source_units:[],test_hooks:[]};
 });
 const port_rows=p.bindings.map((b,n)=>{
  const proposed_in=projection.filter(q=>q.ports.some(x=>x.record===n+1)).map(q=>q.id);
  const fixture=b.provider.startsWith("fixture:");
  return {record:n+1,id:b.id,reference_provider:b.provider,reference_consumers:b.consumers,reference_profiles:b.profiles,kind:b.kind,proposed_in,
   state:fixture?"HOST_FIXTURE_EXCLUDED":proposed_in.length?"REQUIRED_IN_PROPOSAL_UNAVAILABLE":"NOT_SELECTED_UNAVAILABLE",
   actual_provider:null,actual_registered:false};
 });
 const features=d.features.map(f=>({id:f.id,neutral_disposition:f.neutral_disposition,proposal:f.proposal,decision_routes:f.decision_routes,actual_selected:null,actual_admitted:false,state:"UNAVAILABLE_NOT_ADMITTED"}));
 return {schema_version:1,revision:735,status:"PROPOSED_COMPOSITION_ONLY",source_inputs:i.source_inputs,authority:{product_build:false,physical_operation:false,write:false,external_operation:false,independent_acceptance:false,product_acceptance:false,release:false},
  profiles:projection,module_rows,port_rows,features,exclusions:{fixture_roots:fixtureRoots,other_unadmitted_source_roots:nonAdmittedRoots,production_source_units:[],registered_routes:[],test_hooks:[],actual_build_manifest:null},
  limitations:"Logical proposal only. No actual provider, generated SDK graph, retained/entry-reachable code or physical/independent qualification. All real provider identities remain unavailable until Q05."};
}
function validateManifest(m,reference){
 const errors=[];
 if(!props(m,Object.keys(reference)))return ["closed manifest schema"];
 for(const k of ["schema_version","revision","status","source_inputs","authority","limitations"])if(!same(m[k],reference[k]))errors.push("identity/authority "+k);
 if(!Array.isArray(m.profiles)||m.profiles.length!==reference.profiles.length)errors.push("profile coverage");
 else for(const [n,q] of m.profiles.entries()){
  const r=reference.profiles[n];
  if(!props(q,Object.keys(r))){errors.push("profile schema "+n);continue;}
  if(!same(q,r))errors.push("profile identity/graph/ports/admission/route or source exclusion "+r.id);
 }
 for(const [key,id,label] of [["module_rows","id","module owner"],["port_rows","record","stable port owner"],["features","id","optional capability"]]){
  const a=m[key],b=reference[key];
  if(!Array.isArray(a)||a.length!==b.length){errors.push(label+" coverage");continue;}
  if(new Set(a.map(x=>x?.[id])).size!==a.length)errors.push(label+" duplicate");
  for(const [n,row] of a.entries())if(!same(row,b[n]))errors.push(label+" mismatch "+b[n][id]);
 }
 if(!same(m.exclusions,reference.exclusions))errors.push("test/source/route exclusion");
 return errors;
}
function parseManifest(raw){
 check(Buffer.byteLength(raw)<=512*1024,"manifest size bound");
 const m=JSON.parse(raw);
 check(canonical(m)===raw,"noncanonical or duplicate JSON fields");
 return m;
}
function selftest(reference,i){
 const row=(x,id)=>x.module_rows.find(m=>m.id===id);
 const port=(x,n)=>x.port_rows.find(b=>b.record===n);
 const cases=[
 ["missing required logical module",x=>x.module_rows.splice(2,1),"module owner coverage"],
 ["duplicate logical module owner",x=>x.module_rows[2]=clone(x.module_rows[1]),"module owner duplicate"],
 ["different owner for module",x=>row(x,"thm_safety").logical_owner="thm_runtime","module owner mismatch"],
 ["invent physical provider",x=>row(x,"thm_actuator_hal").actual_provider="thm_actuator_hal","module owner mismatch"],
 ["mock as production",x=>row(x,"thm_hal").actual_provider="fixture:host_input","module owner mismatch"],
 ["missing stable port",x=>x.port_rows.pop(),"stable port owner coverage"],
 ["duplicate stable port",x=>x.port_rows[2]=clone(x.port_rows[1]),"stable port owner duplicate"],
 ["stable record reorder",x=>[x.port_rows[1],x.port_rows[2]]=[x.port_rows[2],x.port_rows[1]],"stable port owner mismatch"],
 ["changed raw actuator owner",x=>port(x,14).reference_provider="thm_runtime","stable port owner mismatch"],
 ["host fixture promoted",x=>port(x,2).proposed_in.push("CORE-FIRST"),"stable port owner mismatch"],
 ["invent actual registration",x=>port(x,3).actual_registered=true,"stable port owner mismatch"],
 ["missing required profile provider",x=>x.profiles[0].modules=x.profiles[0].modules.filter(m=>m!=="thm_safety"),"profile identity"],
 ["duplicate profile port",x=>x.profiles[0].ports.push(clone(x.profiles[0].ports[0])),"profile identity"],
 ["cycle in proposed graph",x=>x.profiles[0].compile_edges.push({consumer:"thm_contracts",provider:"thm_app"}),"profile identity"],
 ["raw actuator bypass",x=>x.profiles[0].compile_edges.push({consumer:"thm_runtime",provider:"thm_actuator_hal"}),"profile identity"],
 ["missing mandatory binding",x=>x.profiles[0].ports=x.profiles[0].ports.filter(b=>b.id!=="local_stop"),"profile identity"],
 ["optional provider silently selected",x=>x.profiles[1].selection.features.push("printer_bambu"),"profile identity"],
 ["unauthorized route",x=>x.profiles[1].registered_routes.push("/preferences"),"profile identity"],
 ["unknown profile substitution",x=>x.profiles[1].id="product_candidate","profile identity"],
 ["production source in profile",x=>x.profiles[0].production_source_units.push("firmware/host/mock.cpp"),"profile identity"],
 ["test hook in module",x=>row(x,"thm_config").test_hooks.push("fixture_hook"),"module owner mismatch"],
 ["test hook in production manifest",x=>x.exclusions.test_hooks.push("test_callback"),"test/source/route exclusion"],
 ["remove fixture exclusion",x=>x.exclusions.fixture_roots.pop(),"test/source/route exclusion"],
 ["production source in exclusions",x=>x.exclusions.production_source_units.push("firmware/candidate_signed_exchange/tls_linux/main/runtime.cpp"),"test/source/route exclusion"],
 ["false product build",x=>x.authority.product_build=true,"identity/authority"],
 ["false external authority",x=>x.authority.external_operation=true,"identity/authority"],
 ["actual optional capability",x=>x.features.find(f=>f.id==="BLE").actual_admitted=true,"optional capability mismatch"],
 ["wrong source identity",x=>x.source_inputs[0].sha256="0".repeat(64),"identity/authority"],
 ["unknown manifest field",x=>x.deploy=true,"closed manifest schema"]
 ];
 const outcomes=cases.map(([name,mutate,reason])=>{const x=clone(reference);mutate(x);const errors=validateManifest(x,reference);return {name,rejected:errors.some(e=>e.includes(reason)),errors:errors.slice(0,2)};});
 // Reject ambiguous wire representation before object validation.
 for(const [name,raw] of [["duplicate JSON field",canonical(reference).replace('"revision": 735,','"revision": 735,\n  "revision": 735,')],["invalid JSON","{"],["overlong JSON"," ".repeat(512*1024+1)]]){
  let rejected=false;try{parseManifest(raw)}catch{rejected=true;}outcomes.push({name,rejected});
 }
 // A freshly regenerated manifest must not legitimize corrupt canonical
 // references. These mutations exercise independent graph/port/trace checks.
 const referenceCases=[
  ["reference graph cycle",x=>x.graph.modules.find(m=>m.id==="thm_contracts").private_deps.push("thm_platform")],
  ["reference port duplicate owner",x=>x.ports.bindings[13].provider="thm_runtime"],
  ["reference trace stable-number drift",x=>x.plan.trace_register.ports[1].record=3],
  ["reference port fixture cross-profile",x=>x.ports.bindings[1].profiles.push("product_candidate")],
  ["reference profile substitution",x=>x.dossier.design_projections[1].selection.features.push("printer_bambu")],
  ["reference invented qualification",x=>x.dossier.product_build_authorized=true],
  ["reference optional scope admitted",x=>x.dossier.features.find(f=>f.id==="BLE").admitted=true],
  ["reference missing module trace",x=>x.plan.trace_register.modules.pop()]
 ];
 for(const [name,mutate] of referenceCases){
  const x=clone(i);mutate(x);let rejected=false;
  try{expected(x)}catch{rejected=true;}
  outcomes.push({name,rejected});
 }
 return outcomes;
}
if(require.main===module){
 try{
  const i=inputs(),ref=expected(i);
  if(process.argv[2]==="--emit"){check(process.argv.length===3,"unexpected argument");process.stdout.write(canonical(ref));}
  else{
   check(process.argv.length<=3,"unexpected arguments");
   const f=process.argv[2]||path.join(root,manifestPath);
   check(fs.statSync(f).size<=512*1024,"manifest size bound");
   const m=parseManifest(fs.readFileSync(f,"utf8"));
   const errors=validateManifest(m,ref);
   check(errors.length===0,errors.join("; "));
   const negative_cases=selftest(ref,i);
   check(negative_cases.every(x=>x.rejected),"negative mutation admitted");
   console.log("THERMION_PROPOSED_COMPOSITION "+JSON.stringify({revision:735,manifest_sha256:sha(canonical(m)),modules:m.module_rows.length,port_records:m.port_rows.length,features:m.features.length,profiles:m.profiles.map(q=>({id:q.id,...q.stats})),excluded_host_ports:m.port_rows.filter(b=>b.state==="HOST_FIXTURE_EXCLUDED").length,actual_providers:0,registered_routes:0,production_source_units:0,scope:"PROPOSED_ONLY",negative_cases,passed:true}));
   console.log("THERMION_PROPOSED_COMPOSITION_CHECKS "+negative_cases.length+"/"+negative_cases.length+" PASS");
  }
 }catch(e){console.error("THERMION_PROPOSED_COMPOSITION_REFUSED "+e.message);process.exitCode=1;}
}
module.exports={expected,validateManifest,parseManifest,selftest};
