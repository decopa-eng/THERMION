#!/usr/bin/env node
"use strict";
// Offline comparison of declared normalized samples; no device operations.
const fs=require("node:fs");
const {validate,reader}=require("./check_optimization_intake.cjs");
function compareRam03(input, scenarioIds) {
 const req=(ok,msg)=>{if(!ok)throw Error(msg)};
 const keys=(v,n,label)=>req(v!==null&&typeof v==="object"&&!Array.isArray(v)&&Object.keys(v).length===n.length&&n.every(k=>Object.hasOwn(v,k)),label+" fields");
 const uint=v=>Number.isSafeInteger(v)&&v>=0;
 const id=v=>typeof v==="string"&&/^[A-Za-z0-9][A-Za-z0-9_.:-]{0,127}$/.test(v);
 const same=(a,b)=>JSON.stringify([...a].sort())===JSON.stringify([...b].sort());
 const pools=["internal_8bit","internal_dma_8bit"];
 req(Array.isArray(scenarioIds)&&scenarioIds.length>0&&scenarioIds.length<=128&&scenarioIds.every(id)&&new Set(scenarioIds).size===scenarioIds.length,"scenario inventory");
 keys(input,["baseline","candidate"],"comparison");
 function stream(doc,schema){
  keys(doc,["schema","scenarios"],"stream");
  req(doc.schema===schema&&Array.isArray(doc.scenarios)&&doc.scenarios.length===scenarioIds.length,"stream identity");
  const m=new Map();
  for(const row of doc.scenarios){
   keys(row,["scenario_id","boot_id","samples"],"scenario");
   req(id(row.scenario_id)&&id(row.boot_id)&&!m.has(row.scenario_id)&&Array.isArray(row.samples)&&row.samples.length>=2&&row.samples.length<=4096,"scenario row");
   m.set(row.scenario_id,row);
  }
  req(same(m.keys(),scenarioIds),"scenario coverage");
  return m;
 }
 function interval(row,previous){
  req(uint(row.began_us)&&uint(row.ended_us)&&row.began_us>=previous&&row.ended_us>=row.began_us,"sample clock/order");
  return row.ended_us;
 }
 function timing(brackets){
  let observed=0,maxDuration=0,maxGap=0,previous=brackets[0][0];
  for(const [begin,end] of brackets){
   const duration=end-begin;
   observed+=duration;
   maxDuration=Math.max(maxDuration,duration);
   maxGap=Math.max(maxGap,begin-previous);
   previous=end;
  }
  return {span_us:previous-brackets[0][0],observed_duration_sum_us:observed,
          max_sample_duration_us:maxDuration,max_gap_us:maxGap};
 }
 function summarize(side){
  keys(side,["heap_samples","task_stack_samples"],"side");
  const heap=stream(side.heap_samples,"thm.ram03.heap.v1"),stack=stream(side.task_stack_samples,"thm.ram03.stack.v1");
  const rows=new Map();
  for(const scenario of scenarioIds){
   const h=heap.get(scenario),s=stack.get(scenario);
   req(h.boot_id===s.boot_id,"heap/stack boot mismatch");
   const result={heap_samples:h.samples.length,stack_samples:s.samples.length,pools:{},tasks:[]};
   let end=0;
   const heapBrackets=[],stackBrackets=[];
   for(let i=0;i<h.samples.length;i++){
    const row=h.samples[i];keys(row,["sequence","internal_8bit","internal_dma_8bit"],"heap row");
    req(row.sequence===i+1,"heap sequence");
    for(const pool of pools){
     const sample=row[pool];
     keys(sample,["began_us","ended_us","free_bytes","allocated_bytes","largest_free_block","minimum_free_bytes"],"heap sample");
     end=interval(sample,end);
     heapBrackets.push([sample.began_us,sample.ended_us]);
     req(["free_bytes","allocated_bytes","largest_free_block","minimum_free_bytes"].every(k=>uint(sample[k]))&&sample.largest_free_block<=sample.free_bytes&&sample.minimum_free_bytes<=sample.free_bytes,"heap metric");
     const p=result.pools[pool]??={min_observed_free_bytes:sample.free_bytes,min_observed_largest_free_block:sample.largest_free_block,max_observed_allocated_bytes:sample.allocated_bytes,min_reported_per_heap_minima_sum:sample.minimum_free_bytes};
     p.min_observed_free_bytes=Math.min(p.min_observed_free_bytes,sample.free_bytes);
     p.min_observed_largest_free_block=Math.min(p.min_observed_largest_free_block,sample.largest_free_block);
     p.max_observed_allocated_bytes=Math.max(p.max_observed_allocated_bytes,sample.allocated_bytes);
     p.min_reported_per_heap_minima_sum=Math.min(p.min_reported_per_heap_minima_sum,sample.minimum_free_bytes);
    }
   }
   end=0;
   const tasks=new Map();
   for(let i=0;i<s.samples.length;i++){
    const row=s.samples[i];keys(row,["sequence","began_us","ended_us","tasks"],"stack row");
    req(row.sequence===i+1&&Array.isArray(row.tasks)&&row.tasks.length>0&&row.tasks.length<=64,"stack sequence/roster");
    end=interval(row,end);
    stackBrackets.push([row.began_us,row.ended_us]);
    const seen=new Set();
    for(const task of row.tasks){
     keys(task,["task_id","generation","capacity_bytes","high_water_bytes"],"task");
     req(id(task.task_id)&&id(task.generation)&&!seen.has(task.task_id)&&uint(task.capacity_bytes)&&task.capacity_bytes>0&&uint(task.high_water_bytes)&&task.high_water_bytes<=task.capacity_bytes,"stack metric");
     seen.add(task.task_id);
     const old=tasks.get(task.task_id);
     if(i===0)tasks.set(task.task_id,{generation:task.generation,capacity_bytes:task.capacity_bytes,min_reported_high_water_bytes:task.high_water_bytes});
     else {
      req(old&&old.generation===task.generation&&old.capacity_bytes===task.capacity_bytes&&task.high_water_bytes<=old.min_reported_high_water_bytes,"task lifetime/counter mismatch");
      old.min_reported_high_water_bytes=task.high_water_bytes;
     }
    }
    req(same(seen,tasks.keys()),"task roster drift");
   }
   result.tasks=[...tasks.keys()].sort().map(task_id=>{const {capacity_bytes,min_reported_high_water_bytes}=tasks.get(task_id);return {task_id,capacity_bytes,min_reported_high_water_bytes,max_implied_used_since_lifetime_start_bytes:capacity_bytes-min_reported_high_water_bytes}});
   result.heap_timing=timing(heapBrackets);
   result.stack_timing=timing(stackBrackets);
   rows.set(scenario,result);
  }
  return rows;
 }
 const b=summarize(input.baseline),c=summarize(input.candidate);
 const delta=(a,b,fields)=>Object.fromEntries(fields.map(k=>[k,b[k]-a[k]]));
 const scenarios=[...scenarioIds].sort().map(scenario_id=>{
  const a=b.get(scenario_id),z=c.get(scenario_id);
  req(a.heap_samples===z.heap_samples&&a.stack_samples===z.stack_samples&&same(a.tasks.map(t=>t.task_id),z.tasks.map(t=>t.task_id)),"unmatched declared sample counts/roster");
  return {scenario_id,baseline:a,candidate:z,pool_deltas:Object.fromEntries(pools.map(p=>[p,delta(a.pools[p],z.pools[p],Object.keys(a.pools[p]))])),timing_deltas:{heap:delta(a.heap_timing,z.heap_timing,Object.keys(a.heap_timing)),stack:delta(a.stack_timing,z.stack_timing,Object.keys(a.stack_timing))},task_deltas:a.tasks.map((t,i)=>({task_id:t.task_id,...delta(t,z.tasks[i],["capacity_bytes","min_reported_high_water_bytes","max_implied_used_since_lifetime_start_bytes"])}))};
 });
 return {scope:"RAM03_DECLARED_SAMPLE_CONTENT_COMPARISON_ONLY",scenarios,overlapping_pools_summed:false,sample_cadence_equivalence_verified:false,stack_lifetime_equivalence_verified:false,simultaneous_peak_ram_verified:false,actual_workload_equivalence_verified:false,actual_runtime_measurement_verified:false,instrumentation_cost_verified:false,source_provenance_verified:false,product_acceptance:false,checkpoint_closed:false,physical_operation_authorized:false};
}

function audit(manifest,read){
 if(manifest?.checkpoint!=="RAM-03")throw Error("RAM-03 envelope required");
 const names=new Set(),data={};
 for(const side of ["baseline","candidate"]){
  data[side]={};
  for(const role of ["heap_samples","task_stack_samples"]){
   const item=manifest[side].artifacts[role];
   if(!item||!Number.isSafeInteger(item.bytes)||item.bytes<1||item.bytes>8*1024*1024)throw Error("sample file size");
   names.add(item.file);
  }
 }
 const snapshots=new Map();
 const envelope=validate(manifest,(name,size)=>{
  const raw=read(name,size);
  if(names.has(name))snapshots.set(name,raw);
  return raw;
 });
 for(const side of ["baseline","candidate"])for(const role of ["heap_samples","task_stack_samples"])
  data[side][role]=JSON.parse(new TextDecoder("utf-8",{fatal:true}).decode(snapshots.get(manifest[side].artifacts[role].file)));
 return {envelope,comparison:compareRam03(data,manifest.baseline.scenario_ids)};
}
if(require.main===module){
 const args=process.argv.slice(2);
 if(args.length!==2)throw Error("usage: node tools/check_ram03_samples.cjs manifest.json artifact-directory");
 const fd=fs.openSync(args[0],fs.constants.O_RDONLY|fs.constants.O_NOFOLLOW|fs.constants.O_NONBLOCK);
 let raw;
 try{
  const st=fs.fstatSync(fd);if(!st.isFile()||st.size<1||st.size>1024*1024)throw Error("manifest size/type");
  raw=Buffer.alloc(st.size);let pos=0;
  while(pos<raw.length){const n=fs.readSync(fd,raw,pos,raw.length-pos,pos);if(!n)throw Error("manifest truncated");pos+=n;}
  if(fs.fstatSync(fd).size!==raw.length)throw Error("manifest changed size");
 }finally{fs.closeSync(fd)}
 console.log(JSON.stringify(audit(JSON.parse(new TextDecoder("utf-8",{fatal:true}).decode(raw)),reader(args[1])),null,2));
}
module.exports={compareRam03,audit};
