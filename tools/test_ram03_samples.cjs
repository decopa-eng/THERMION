"use strict";
const assert=require("node:assert/strict");
const {compareRam03,audit}=require("./check_ram03_samples.cjs");
const {fixture:envelopeFixture}=require("./test_optimization_intake.cjs");
const {sha}=require("./check_optimization_intake.cjs");
function fixture(){
 const side=(shift,boot)=>{
  const pool=(base,begin)=>({began_us:begin,ended_us:begin+1,free_bytes:base+shift,allocated_bytes:200-shift,largest_free_block:base-5+shift,minimum_free_bytes:base-10+shift});
  return {heap_samples:{schema:"thm.ram03.heap.v1",scenarios:[{scenario_id:"idle",boot_id:boot,samples:[0,1].map(i=>({sequence:i+1,internal_8bit:pool(100-i*5,i*10),internal_dma_8bit:pool(60-i*5,i*10+2)}))}]},task_stack_samples:{schema:"thm.ram03.stack.v1",scenarios:[{scenario_id:"idle",boot_id:boot,samples:[0,1].map(i=>({sequence:i+1,began_us:i*10+4,ended_us:i*10+5,tasks:[{task_id:"worker",generation:"g",capacity_bytes:128,high_water_bytes:64-i*8+shift}]}))}]}};
 };
 return {baseline:side(0,"boot-a"),candidate:side(4,"boot-b")};
}
function selftest(compare,fixture){
 const assert=(ok,msg)=>{if(!ok)throw Error(msg)};
 const good=compare(fixture(),["idle"]);assert(good.scenarios[0].pool_deltas.internal_8bit.min_observed_free_bytes===4,"free delta");assert(good.scenarios[0].pool_deltas.internal_dma_8bit.min_observed_largest_free_block===4,"DMA delta");assert(good.scenarios[0].task_deltas[0].min_reported_high_water_bytes===4,"stack delta");assert(good.checkpoint_closed===false&&!good.overlapping_pools_summed,"scope");
 const h=x=>x.candidate.heap_samples.scenarios[0],s=x=>x.candidate.task_stack_samples.scenarios[0];
 const cases=[
  x=>h(x).boot_id="different",
  x=>h(x).scenario_id="other",
  x=>h(x).samples[1].sequence=3,
  x=>h(x).samples[0].internal_dma_8bit.began_us=0,
  x=>h(x).samples[1].internal_8bit.free_bytes=true,
  x=>h(x).samples[0].internal_8bit.largest_free_block=1000,
  x=>h(x).samples[0].internal_8bit.minimum_free_bytes=1000,
  x=>h(x).samples.push({...h(x).samples[1],sequence:3,internal_8bit:{...h(x).samples[1].internal_8bit,began_us:20,ended_us:21},internal_dma_8bit:{...h(x).samples[1].internal_dma_8bit,began_us:22,ended_us:23}}),
  x=>s(x).samples[1].tasks[0].generation="new",
  x=>s(x).samples[1].tasks[0].high_water_bytes=100,
  x=>s(x).samples[0].tasks[0].high_water_bytes=129,
  x=>s(x).samples[1].tasks[0].capacity_bytes=256,
  x=>s(x).samples[1].tasks[0].task_id="changed",
  x=>s(x).samples[0].tasks.push({...s(x).samples[0].tasks[0]}),
  x=>s(x).samples[1].began_us=1,
  x=>h(x).samples[0].internal_8bit.free_bytes=Number.MAX_SAFE_INTEGER+1,
  x=>h(x).samples[0].internal_8bit.extra=1
 ];
 let rejected=0;for(const mutate of cases){const x=fixture();mutate(x);try{compare(x,["idle"])}catch(e){rejected++;continue}throw Error("mutation accepted "+rejected)}
 return {positive:1,negative:rejected,product_acceptance:false};
}
const result=selftest(compareRam03,fixture);
const f=envelopeFixture("RAM-03"),samples=fixture();
for(const side of ["baseline","candidate"]){
 f.data[side].scenario_ids=["idle"];
 for(const role of ["heap_samples","task_stack_samples"]){
  const item=f.data[side].artifacts[role],raw=Buffer.from(JSON.stringify(samples[side][role]));
  f.files.set(item.file,raw);item.bytes=raw.length;item.sha256=sha(raw);
 }
}
const calls=new Map();
const report=audit(f.data,(name,size)=>{calls.set(name,(calls.get(name)||0)+1);return f.read(name,size)});
assert.equal(report.comparison.scenarios[0].pool_deltas.internal_8bit.min_observed_free_bytes,4);
assert.equal(report.envelope.checkpoint_closed,false);
assert.equal(report.comparison.product_acceptance,false);
assert.equal(calls.size,f.files.size);
assert.ok([...calls.values()].every(n=>n===1));
const meta=f.data.candidate.artifacts.heap_samples,old=f.files.get(meta.file);
f.files.set(meta.file,Buffer.alloc(old.length,1));
assert.throws(()=>audit(f.data,f.read),/artifact mismatch/);
f.files.set(meta.file,old);
f.data.candidate.scenario_ids=["different"];
assert.throws(()=>audit(f.data,f.read),/unmatched board or scenarios/);
console.log("THERMION_RAM03_SAMPLE_SELFTEST "+JSON.stringify({...result,envelope_positive:1,envelope_negative:2}));
