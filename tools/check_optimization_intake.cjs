#!/usr/bin/env node
"use strict";
// Byte identity and matched-envelope validation only. Never an acceptance engine.
const fs=require("node:fs"),path=require("node:path"),crypto=require("node:crypto");
const RULES={
  "FW-03": {
    "stages": [
      "WF-15",
      "WF-16"
    ],
    "shared": [
      "feature_manifest",
      "toolchain_manifest",
      "change_manifest",
      "admission_receipt",
      "comparison_plan"
    ],
    "side": [
      "elf",
      "map",
      "bin",
      "sdkconfig",
      "partition_table",
      "boot_context",
      "section_provider_inventory",
      "build_log"
    ],
    "runtime": false
  },
  "FW-04": {
    "stages": [
      "WF-16",
      "WF-19"
    ],
    "shared": [
      "feature_manifest",
      "toolchain_manifest",
      "change_manifest",
      "admission_receipt",
      "comparison_plan",
      "applicability_review"
    ],
    "side": [
      "elf",
      "map",
      "bin",
      "sdkconfig",
      "partition_table",
      "boot_context",
      "build_log",
      "repeat_build_log",
      "repeat_artifact_manifest",
      "functional_results",
      "safety_results",
      "update_fit_assessment"
    ],
    "runtime": false
  },
  "RAM-03": {
    "stages": [
      "WF-17",
      "WF-19"
    ],
    "shared": [
      "feature_manifest",
      "toolchain_manifest",
      "change_manifest",
      "admission_receipt",
      "comparison_plan",
      "workload_manifest",
      "bench_scope",
      "instrumentation_manifest"
    ],
    "side": [
      "artifact_manifest",
      "sdkconfig",
      "heap_samples",
      "task_stack_samples",
      "instrumentation_comparison",
      "workload_results"
    ],
    "runtime": true
  },
  "RAM-04": {
    "stages": [
      "WF-17",
      "WF-19"
    ],
    "shared": [
      "feature_manifest",
      "toolchain_manifest",
      "change_manifest",
      "admission_receipt",
      "comparison_plan",
      "workload_manifest",
      "bench_scope",
      "instrumentation_manifest"
    ],
    "side": [
      "artifact_manifest",
      "sdkconfig",
      "residency_samples",
      "allocation_failure_results",
      "cleanup_results",
      "deadline_results",
      "workload_results"
    ],
    "runtime": true
  },
  "CPU-03": {
    "stages": [
      "WF-17",
      "WF-19"
    ],
    "shared": [
      "feature_manifest",
      "toolchain_manifest",
      "change_manifest",
      "admission_receipt",
      "comparison_plan",
      "workload_manifest",
      "bench_scope",
      "instrumentation_manifest"
    ],
    "side": [
      "artifact_manifest",
      "sdkconfig",
      "counter_validation",
      "cycle_samples",
      "latency_samples",
      "pm_residency",
      "instrumentation_comparison",
      "workload_results"
    ],
    "runtime": true
  },
  "CPU-04": {
    "stages": [
      "WF-18",
      "WF-19"
    ],
    "shared": [
      "feature_manifest",
      "toolchain_manifest",
      "change_manifest",
      "admission_receipt",
      "comparison_plan",
      "workload_manifest",
      "bench_scope",
      "instrumentation_manifest",
      "deadline_contract"
    ],
    "side": [
      "artifact_manifest",
      "sdkconfig",
      "deadline_results",
      "jitter_samples",
      "fault_results",
      "stress_results",
      "workload_results"
    ],
    "runtime": true
  },
  "WIFI-03": {
    "stages": [
      "WF-17",
      "WF-19"
    ],
    "shared": [
      "feature_manifest",
      "toolchain_manifest",
      "change_manifest",
      "admission_receipt",
      "comparison_plan",
      "workload_manifest",
      "bench_scope",
      "instrumentation_manifest",
      "rf_context"
    ],
    "side": [
      "artifact_manifest",
      "sdkconfig",
      "delivery_samples",
      "throughput_samples",
      "loss_samples",
      "rtt_samples",
      "reconnect_samples",
      "resource_samples",
      "workload_results"
    ],
    "runtime": true
  },
  "WIFI-04": {
    "stages": [
      "WF-17",
      "WF-19"
    ],
    "shared": [
      "feature_manifest",
      "toolchain_manifest",
      "change_manifest",
      "admission_receipt",
      "comparison_plan",
      "workload_manifest",
      "bench_scope",
      "instrumentation_manifest",
      "rf_context"
    ],
    "side": [
      "artifact_manifest",
      "sdkconfig",
      "interruption_results",
      "pressure_results",
      "stale_command_results",
      "local_control_results",
      "workload_results"
    ],
    "runtime": true
  }
};
const req=(ok,msg)=>{if(!ok)throw new Error(msg)};
const hex=(v,n)=>typeof v==="string"&&v.length===n&&/^[a-f0-9]+$/.test(v);
const token=v=>typeof v==="string"&&/^[A-Za-z0-9][A-Za-z0-9_.:-]{0,127}$/.test(v);
const keys=(v,expected,label)=>req(v!==null&&typeof v==="object"&&!Array.isArray(v)&&
 Object.keys(v).length===expected.length&&expected.every(k=>Object.hasOwn(v,k)),label+" fields");
const sha=b=>crypto.createHash("sha256").update(b).digest("hex");
const MAX_FILE=128*1024*1024, MAX_TOTAL=512*1024*1024;

function validate(bundle,readArtifact){
 keys(bundle,["schema_version","scope","checkpoint","stages","change_id","shared","baseline","candidate"],"bundle");
 req(bundle.schema_version===1&&bundle.scope==="UNREVIEWED_PRODUCT_EVIDENCE_INTAKE_ONLY","scope/version");
 req(typeof bundle.checkpoint==="string"&&Object.hasOwn(RULES,bundle.checkpoint),"checkpoint");
 const rule=RULES[bundle.checkpoint];
 req(JSON.stringify(bundle.stages)===JSON.stringify(rule.stages),"stage routing");
 req(token(bundle.change_id),"change identity");
 let seen=new Set(),total=0,count=0;
 function artifacts(set,roles,label){
  keys(set,roles,label);
  for(const role of roles){
   const a=set[role];keys(a,["file","sha256","bytes"],label+"."+role);
   req(typeof a.file==="string"&&/^[A-Za-z0-9][A-Za-z0-9_.-]{0,127}$/.test(a.file)&&
       a.file!=="."&&a.file!==".."&&!seen.has(a.file.toLowerCase()),"unsafe or reused artifact name");
   req(hex(a.sha256,64)&&Number.isSafeInteger(a.bytes)&&a.bytes>0&&a.bytes<=MAX_FILE,"artifact metadata");
   total+=a.bytes;req(total<=MAX_TOTAL,"bundle byte limit");
   const raw=readArtifact(a.file,a.bytes);
   req(Buffer.isBuffer(raw)&&raw.length===a.bytes&&sha(raw)===a.sha256,"artifact mismatch "+label+"."+role);
   seen.add(a.file.toLowerCase());count++;
  }
 }
 artifacts(bundle.shared,rule.shared,"shared");
 const sideFields=["commit","run_id","job_id","profile_sha256","toolchain_sha256","artifacts",...(rule.runtime?["workload_sha256","bench_sha256","instrumentation_sha256","board_id","scenario_ids"]:[])];
 for(const name of ["baseline","candidate"]){
  const s=bundle[name];keys(s,sideFields,name);
  req(hex(s.commit,40)&&typeof s.run_id==="string"&&/^[1-9][0-9]{0,19}$/.test(s.run_id)&&typeof s.job_id==="string"&&/^[1-9][0-9]{0,19}$/.test(s.job_id),name+" source identity");
  req(s.profile_sha256===bundle.shared.feature_manifest.sha256&&s.toolchain_sha256===bundle.shared.toolchain_manifest.sha256,name+" profile/toolchain mismatch");
  if(rule.runtime){
   req(s.workload_sha256===bundle.shared.workload_manifest.sha256&&s.bench_sha256===bundle.shared.bench_scope.sha256&&s.instrumentation_sha256===bundle.shared.instrumentation_manifest.sha256,name+" runtime context mismatch");
   req(token(s.board_id)&&Array.isArray(s.scenario_ids)&&s.scenario_ids.length>0&&s.scenario_ids.length<=128&&s.scenario_ids.every(token)&&new Set(s.scenario_ids).size===s.scenario_ids.length,name+" scenario/board identity");
  }
  artifacts(s.artifacts,rule.side,name+".artifacts");
 }
 const a=bundle.baseline,b=bundle.candidate;
 req(a.commit!==b.commit||a.artifacts.sdkconfig.sha256!==b.artifacts.sdkconfig.sha256,"no distinct candidate source/config");
 req(a.run_id!==b.run_id||a.job_id!==b.job_id,"reused execution identity");
 if(rule.runtime)req(a.board_id===b.board_id&&JSON.stringify([...a.scenario_ids].sort())===JSON.stringify([...b.scenario_ids].sort()),"unmatched board or scenarios");
 return {scope:"BYTE_VERIFIED_MATCHED_ENVELOPE_ONLY",checkpoint:bundle.checkpoint,stages:rule.stages,
  artifact_count:count,artifact_bytes:total,matched_declared_context:true,
  content_semantics_verified:false,source_provenance_verified:false,review_authenticity_verified:false,
  actual_workload_equivalence_verified:false,product_acceptance:false,physical_operation_authorized:false,
  checkpoint_closed:false,requires_independent_review:true};
}

function reader(directory){
 const root=fs.realpathSync(directory);
 req(fs.statSync(root).isDirectory(),"artifact root");
 return (name,bytes)=>{
  req(typeof name==="string"&&/^[A-Za-z0-9][A-Za-z0-9_.-]{0,127}$/.test(name),"unsafe artifact path");
  const file=path.join(root,name);
  req(!fs.lstatSync(file).isSymbolicLink()&&fs.realpathSync(file)===file,"artifact path escape");
  const fd=fs.openSync(file,fs.constants.O_RDONLY|fs.constants.O_NOFOLLOW|fs.constants.O_NONBLOCK);
  try{
   const st=fs.fstatSync(fd);
   req(st.isFile()&&st.size===bytes&&bytes<=MAX_FILE,"artifact file type/size");
   const raw=Buffer.alloc(bytes);let offset=0;
   while(offset<bytes){const n=fs.readSync(fd,raw,offset,bytes-offset,offset);req(n>0,"artifact truncated");offset+=n;}
   const after=fs.fstatSync(fd);
   req(after.size===st.size&&after.mtimeMs===st.mtimeMs&&after.ctimeMs===st.ctimeMs,"artifact changed during read");
   return raw;
  }finally{fs.closeSync(fd)}
 };
}

function parseEvidenceText(source){
 // Native parser owns JSON grammar. Scan the same valid text to reject ambiguity
 // which JSON.parse would discard, and numeric lexemes outside the intake schema.
 const parsed=JSON.parse(source);
 let i=0;
 const whitespace=()=>{while(i<source.length&&" \t\r\n".includes(source[i]))i++};
 function string(){
  const start=i++;
  while(i<source.length){
   const ch=source[i++];
   if(ch==="\\")i++;
   else if(ch==='"')return JSON.parse(source.slice(start,i));
  }
  throw Error("unterminated evidence string");
 }
 function scan(depth){
  if(depth>64)throw Error("evidence JSON nesting limit");
  whitespace();
  const ch=source[i];
  if(ch==="{"){
   i++;whitespace();
   const seen=new Set();
   if(source[i]==="}"){i++;return}
   for(;;){
    whitespace();
    const key=string();
    if(seen.has(key))throw Error("duplicate evidence JSON key");
    seen.add(key);
    whitespace();i++;scan(depth+1);whitespace();
    if(source[i++]==="}")return;
   }
  }
  if(ch==="["){
   i++;whitespace();
   if(source[i]==="]"){i++;return}
   for(;;){
    scan(depth+1);whitespace();
    if(source[i++]==="]")return;
   }
  }
  if(ch==='"'){string();return}
  const start=i;
  while(i<source.length&&!",]} \t\r\n".includes(source[i]))i++;
  const token=source.slice(start,i);
  if(token==="true"||token==="false"||token==="null")return;
  if(!/^(0|[1-9][0-9]*)$/.test(token)||!Number.isSafeInteger(Number(token)))
   throw Error("noncanonical or unsafe evidence integer");
 }
 scan(0);whitespace();
 if(i!==source.length)throw Error("evidence JSON trailing content");
 return parsed;
}

function parseEvidenceJson(raw){
 req(Buffer.isBuffer(raw),"evidence JSON byte input");
 // Preserve BOM so the native JSON grammar rejects it, and reject invalid UTF-8.
 return parseEvidenceText(new TextDecoder("utf-8",{fatal:true,ignoreBOM:true}).decode(raw));
}

function readManifest(file){
 const fd=fs.openSync(file,fs.constants.O_RDONLY|fs.constants.O_NOFOLLOW|fs.constants.O_NONBLOCK);
 try{
  const st=fs.fstatSync(fd);
  req(st.isFile()&&st.size>0&&st.size<=1024*1024,"manifest size/type");
  const raw=Buffer.alloc(st.size);
  let off=0;
  while(off<raw.length){const n=fs.readSync(fd,raw,off,raw.length-off,off);req(n>0,"manifest truncated");off+=n;}
  const after=fs.fstatSync(fd);
  req(after.size===st.size&&after.mtimeMs===st.mtimeMs&&after.ctimeMs===st.ctimeMs,"manifest changed");
  return parseEvidenceJson(raw);
 }finally{fs.closeSync(fd)}
}

if(require.main===module){
 const args=process.argv.slice(2);
 req(args.length===2,"usage: node tools/check_optimization_intake.cjs manifest.json artifact-directory");
 const result=validate(readManifest(args[0]),reader(args[1]));
 console.log(JSON.stringify(result,null,2));
}
module.exports={RULES,validate,reader,sha,parseEvidenceJson,readManifest};
