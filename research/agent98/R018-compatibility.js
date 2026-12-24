"use strict";
// Original abstract compatibility model; no storage, image or device operations.
function model(){
 const states=["absent","damaged","stale","current"], booleans=[false,true];
 const cases=[],mutants={ignoreImage:0,ignoreBackend:0,ignoreIntegrity:0,ignoreFreshness:0,ignoreSchema:0},witnesses={};
 function decide(x,omit=""){
  if(!x.imageEligible&&omit!=="ignoreImage")return "blocked_image";
  if(!x.backendReadable&&omit!=="ignoreBackend")return "blocked_backend";
  const candidates=x.reader===1?["old"]:x.legacyDecode?["new","old"]:["new"];
  if(omit==="ignoreSchema")candidates.push(...["old","new"].filter(k=>!candidates.includes(k)));
  const valid=candidates.filter(k=>x[k]==="current"||(omit==="ignoreIntegrity"&&x[k]==="damaged")||(omit==="ignoreFreshness"&&x[k]==="stale"));
  if(valid.length)return "review_"+valid[0];
  return candidates.some(k=>x[k]==="stale")?"stale_read_only":"blocked_record";
 }
 for(const reader of [1,2])for(const imageEligible of booleans)for(const backendReadable of booleans)for(const legacyDecode of booleans)for(const old of states)for(const next of states){
   const x={reader,imageEligible,backendReadable,legacyDecode,old,new:next};
   // independent eligibility oracle; newer schema takes precedence only for newer reader
   const expected=imageEligible&&backendReadable&&(reader===1?old==="current":next==="current"||(legacyDecode&&old==="current"));
   const r=decide(x);if(r.startsWith("review_")!==expected)throw Error("oracle mismatch");
   cases.push({...x,result:r});
   for(const m of Object.keys(mutants)){const z=decide(x,m);if(!expected&&z.startsWith("review_")){mutants[m]++;witnesses[m]??={...x,baseline:r,mutant:z}}}
 }
 // Completed-boundary snapshots, not physical writes. "current" means independently
 // established latest semantic generation; no serial format or safety data defined.
 const traces=[];
 for(const layout of ["overwrite","two_copies_shared_backend","two_copies_separate_legacy_backend"]){
  for(const backendUpgrade of booleans){
   const snapshots=[
    {phase:"before_update",old:"current",new:"absent",oldBackend:true,newBackend:true,oldImage:true},
    {phase:"new_record_staged",old:layout==="overwrite"?"absent":"current",new:"current",oldBackend:true,newBackend:true,oldImage:true},
    {phase:"backend_format_changed_if_requested",old:layout==="overwrite"?"absent":"current",new:"current",oldBackend:!backendUpgrade||layout==="two_copies_separate_legacy_backend",newBackend:true,oldImage:true},
    {phase:"new_image_confirmed",old:layout==="overwrite"?"absent":"current",new:"current",oldBackend:!backendUpgrade||layout==="two_copies_separate_legacy_backend",newBackend:true,oldImage:true},
    {phase:"new_semantic_generation",old:layout==="overwrite"?"absent":"stale",new:"current",oldBackend:!backendUpgrade||layout==="two_copies_separate_legacy_backend",newBackend:true,oldImage:true},
    {phase:"old_image_retirement_explicitly_observed",old:"absent",new:"current",oldBackend:!backendUpgrade||layout==="two_copies_separate_legacy_backend",newBackend:true,oldImage:false}
   ];
   for(const s of snapshots){const legacy=decide({reader:1,imageEligible:s.oldImage,backendReadable:s.oldBackend,legacyDecode:false,old:s.old,new:s.new});const modern=decide({reader:2,imageEligible:true,backendReadable:s.newBackend,legacyDecode:true,old:s.old,new:s.new});traces.push({layout,backendUpgrade,...s,legacy,modern})}
  }
 }
 const totals={};for(const c of cases)totals[c.result]=(totals[c.result]||0)+1;
 if(cases.length!==256||traces.length!==36||Object.values(mutants).some(x=>x===0))throw Error("coverage");
 return {cases,totals,mutants,witnesses,traces};
}
console.log(JSON.stringify(model(),null,2));
