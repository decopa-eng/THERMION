// Original research-only in-memory configuration fixture.
function run(){
 // Original synthetic configuration envelope. No storage, networking or product fields.
 function apply(old,patch,expectedRevision,m="none"){
  if(m!=="revision"&&expectedRevision!==old.rev)return {status:"conflict",state:old};
  if(patch===null||typeof patch!=="object"||Array.isArray(patch))return {status:"invalid",state:old};
  const keys=Object.keys(patch);
  if(m!=="unknown"&&keys.some(k=>!["label","quota"].includes(k)))return {status:"invalid",state:old};
  const next=m==="replace"?{label:"",quota:0}:{label:old.label,quota:old.quota};
  for(const k of keys){
   if(k==="label"&&(typeof patch[k]!=="string"||patch[k].length>4))return {status:"invalid",state:old};
   if(k==="quota"&&(typeof patch[k]!=="number"||!Number.isInteger(patch[k])||patch[k]<0||patch[k]>8)){
     if(m!=="range")return {status:"invalid",state:old};
   }
   if(k==="label"||k==="quota")next[k]=patch[k];
   if(m==="partial_commit")Object.assign(old,next);
  }
  if(keys.length===0)return {status:"unchanged",state:old};
  return {status:"accepted",state:{...next,rev:old.rev+1}};
 }
 const orig={label:"ab",quota:3,rev:5};
 const o=(status,state=orig)=>({status,state});
 const cases=[
 ["single_label",{label:"xy"},5,o("accepted",{label:"xy",quota:3,rev:6})],
 ["single_quota",{quota:0},5,o("accepted",{label:"ab",quota:0,rev:6})],
 ["full",{label:"",quota:8},5,o("accepted",{label:"",quota:8,rev:6})],
 ["empty",{},5,o("unchanged")],
 ["stale",{quota:2},4,o("conflict")],
 ["future_rev",{quota:2},6,o("conflict")],
 ["unknown",{other:1},5,o("invalid")],
 ["unknown_with_valid",{label:"xy",other:1},5,o("invalid")],
 ["long_label",{label:"abcde"},5,o("invalid")],
 ["type_label",{label:null},5,o("invalid")],
 ["negative",{quota:-1},5,o("invalid")],
 ["above",{quota:9},5,o("invalid")],
 ["fraction",{quota:0.5},5,o("invalid")],
 ["nan",{quota:NaN},5,o("invalid")],
 ["string_number",{quota:"4"},5,o("invalid")],
 ["atomic_reject",{label:"xy",quota:9},5,o("invalid")],
 ["array",[],5,o("invalid")],
 ["null",null,5,o("invalid")]
 ];
 const execute=m=>cases.map(([name,patch,rev,expected])=>{
 const old={...orig};const actual=apply(old,patch,rev,m);
 const pass=JSON.stringify(actual)===JSON.stringify(expected)&&JSON.stringify(old)===JSON.stringify(orig);
 return {name,expected,actual,old_unchanged:JSON.stringify(old)===JSON.stringify(orig),pass};
 });
 const base=execute("none"),mutants=["revision","unknown","replace","range","partial_commit"].map(name=>({name,detected_by:execute(name).filter(x=>!x.pass).map(x=>x.name)}));
 if(base.some(x=>!x.pass)||mutants.some(x=>!x.detected_by.length))throw Error("oracle failure");
 return {result:"PASS",baseline:base.length,mutants:mutants.length,executions:base.length*(mutants.length+1),base,mutation_results:mutants,scope:"synthetic two-field in-memory patch test, not serialization, NVS, real concurrency, product settings or firmware"};
}
console.log(JSON.stringify(run(),null,2));
