"use strict";
const assert=require("node:assert/strict"),fs=require("node:fs"),os=require("node:os"),path=require("node:path");
const {RULES,validate,reader,sha,parseEvidenceJson,readManifest}=require("./check_optimization_intake.cjs");
const copy=x=>JSON.parse(JSON.stringify(x));
function fixture(checkpoint){
 const rule=RULES[checkpoint],files=new Map();
 function entries(roles,prefix){
  return Object.fromEntries(roles.map(role=>{
   const file=prefix+"-"+role+".dat",raw=Buffer.from("synthetic "+file);
   files.set(file,raw);
   return [role,{file,sha256:sha(raw),bytes:raw.length}];
  }));
 }
 const shared=entries(rule.shared,"shared");
 function side(name,commit,id){
  return {commit,run_id:id,job_id:id,profile_sha256:shared.feature_manifest.sha256,
   toolchain_sha256:shared.toolchain_manifest.sha256,artifacts:entries(rule.side,name),
   ...(rule.runtime?{workload_sha256:shared.workload_manifest.sha256,bench_sha256:shared.bench_scope.sha256,
    instrumentation_sha256:shared.instrumentation_manifest.sha256,board_id:"synthetic-board",scenario_ids:["startup","idle"]}:{})};
 }
 const data={schema_version:1,scope:"UNREVIEWED_PRODUCT_EVIDENCE_INTAKE_ONLY",checkpoint,stages:rule.stages,
  change_id:"synthetic-change",shared,baseline:side("baseline","a".repeat(40),"1"),candidate:side("candidate","b".repeat(40),"2")};
 return {data,files,read:name=>files.get(name)};
}
function run(){
 let positive=0,negative=0;
 for(const id of Object.keys(RULES)){
  const f=fixture(id),out=validate(f.data,f.read);
  assert.equal(out.checkpoint,id);assert.equal(out.artifact_count,f.files.size);
  for(const key of ["content_semantics_verified","source_provenance_verified","review_authenticity_verified","actual_workload_equivalence_verified","product_acceptance","physical_operation_authorized","checkpoint_closed"])assert.equal(out[key],false);
  positive++;
  for(const role of RULES[id].shared){
   const x=copy(f.data);delete x.shared[role];
   assert.throws(()=>validate(x,f.read));negative++;
  }
  for(const name of ["baseline","candidate"])for(const role of RULES[id].side){
   const x=copy(f.data);delete x[name].artifacts[role];
   assert.throws(()=>validate(x,f.read));negative++;
  }
 }
 const f=fixture("RAM-03"),a=f.data;
 const cases=[
  x=>x.scope="MOCK",x=>x.schema_version=true,x=>x.stages=["WF-04","WF-19"],x=>x.checkpoint="OTHER",
  x=>x.product_acceptance=true,x=>x.candidate.profile_sha256="c".repeat(64),
  x=>x.candidate.toolchain_sha256="c".repeat(64),x=>x.candidate.workload_sha256="c".repeat(64),
  x=>x.candidate.bench_sha256="c".repeat(64),x=>x.candidate.instrumentation_sha256="c".repeat(64),
  x=>x.candidate.board_id="different",x=>x.candidate.scenario_ids=["idle"],
  x=>x.candidate.scenario_ids=["idle","idle"],x=>x.candidate.commit="main",
  x=>x.candidate.run_id="unknown",
  x=>{x.candidate.run_id=x.baseline.run_id;x.candidate.job_id=x.baseline.job_id},
  x=>x.shared.feature_manifest.file="../outside",x=>x.shared.feature_manifest.file="/tmp/escape",
  x=>x.shared.feature_manifest.file=x.shared.toolchain_manifest.file.toUpperCase(),
  x=>x.shared.feature_manifest.bytes=true,x=>x.shared.feature_manifest.bytes=0,
  x=>x.shared.feature_manifest.bytes=128*1024*1024+1,
  x=>x.shared.feature_manifest.sha256="0".repeat(64),
  x=>x.shared.feature_manifest.bytes++,x=>x.candidate.artifacts.extra=x.candidate.artifacts.sdkconfig,
  x=>{delete x.candidate.commit;delete x.candidate.job_id;x.candidate["commit|job_id"]="ambiguous"}
 ];
 for(const mutate of cases){const x=copy(a);mutate(x);assert.throws(()=>validate(x,f.read));negative++}
 let x=copy(a);const config=x.candidate.artifacts.sdkconfig;const base=a.baseline.artifacts.sdkconfig;
 const same=new Map(f.files);same.set(config.file,f.files.get(base.file));config.sha256=base.sha256;config.bytes=base.bytes;x.candidate.commit=x.baseline.commit;
 assert.throws(()=>validate(x,n=>same.get(n)),/no distinct candidate/);negative++;
 let swapped=copy(a);swapped.candidate.scenario_ids.reverse();assert.equal(validate(swapped,f.read).matched_declared_context,true);positive++;
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),"thm-intake-"));
 try{
  for(const [file,raw] of f.files)fs.writeFileSync(path.join(dir,file),raw);
  assert.equal(validate(a,reader(dir)).artifact_count,f.files.size);positive++;
  const artifact=a.shared.feature_manifest;const file=path.join(dir,artifact.file);
  fs.writeFileSync(file,Buffer.alloc(artifact.bytes,7));assert.throws(()=>validate(a,reader(dir)),/artifact mismatch/);negative++;
  fs.unlinkSync(file);fs.symlinkSync(path.join(dir,a.shared.toolchain_manifest.file),file);
  assert.throws(()=>validate(a,reader(dir)),/artifact path escape/);negative++;
  fs.unlinkSync(file);fs.mkdirSync(file);assert.throws(()=>validate(a,reader(dir)));negative++;
 }finally{fs.rmSync(dir,{recursive:true,force:true})}
 const strictGood=["{\"a\":1,\"b\":[{\"a\":0},true,null,\"a\\\\b\"]}","{\"a\":1,\"nested\":{\"a\":2}}","{\"x\":\"\\\"a\\\":1,\\\"a\\\":2\",\"y\":9007199254740991}"," [ {}, [], 0 ] "];
 const strictBad=["{\"a\":1,\"a\":2}","{\"a\":1,\"\\u0061\":2}","{\"x\":[{\"a\":1,\"a\":2}]}","{\"a\":1.0000000000000001}","{\"a\":1e0}","{\"a\":9007199254740992}","{\"a\":-0}","{\"a\":-1}","{\"a\":1,}","[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[0]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]]","﻿{}","{\"a\":1} trailing"];
 for(const value of strictGood)assert.deepEqual(parseEvidenceJson(Buffer.from(value)),JSON.parse(value));
 for(const value of strictBad)assert.throws(()=>parseEvidenceJson(Buffer.from(value)));
 assert.throws(()=>parseEvidenceJson(Buffer.from([0x7b,0x22,0xff,0x22,0x3a,0x31,0x7d])));
 const strictDir=fs.mkdtempSync(path.join(os.tmpdir(),"thm-strict-"));
 try{
  const manifest=path.join(strictDir,"manifest.json");
  fs.writeFileSync(manifest,JSON.stringify(a));
  assert.deepEqual(readManifest(manifest),a);
  fs.writeFileSync(manifest,'{"schema_version":1,"schema_version":1}');
  assert.throws(()=>readManifest(manifest),/duplicate evidence JSON key/);
  fs.symlinkSync(manifest,path.join(strictDir,"link"));
  assert.throws(()=>readManifest(path.join(strictDir,"link")));
 }finally{fs.rmSync(strictDir,{recursive:true,force:true})}
 console.log("THERMION_STRICT_EVIDENCE_JSON_SELFTEST "+JSON.stringify({positive:strictGood.length+1,negative:strictBad.length+3}));
 console.log("THERMION_OPTIMIZATION_INTAKE_SELFTEST "+JSON.stringify({positive,negative,checkpoints:Object.keys(RULES).length,product_acceptance:false}));
}
if(require.main===module)run();
module.exports={fixture,run};
