#!/usr/bin/env node
// Independent offline observation research only.
function runTests(){
 const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
 const map=s=>Number.isInteger(s)&&s>=0&&s<=10?([2,3,6,7,8].includes(s)?3:[4,5].includes(s)?4:0):null;
 for(let i=0;i<=10;i++)check("screen_state_"+i,map(i)===[0,0,3,3,4,4,3,3,3,0,0][i]);
 for(const v of [-1,11,2.1,"2",null])check("invalid_state_"+v,map(v)===null);
 const screenContext=v=>v===3?"work_or_transition":v===4?"paused_context":v===0?"ambiguous":"unknown";
 for(const [v,x] of [[0,"ambiguous"],[3,"work_or_transition"],[4,"paused_context"],[2,"unknown"],[null,"unknown"]])check("context_"+v,screenContext(v)===x);
 function nozzle(cap,reading){if(cap!==true)return null;return typeof reading==="number"&&Number.isFinite(reading)?reading:null;}
 for(const [i,[c,v,x]] of [[false,99,null],[null,20,null],[true,0,0],[true,25,25],[true,NaN,null],[true,"25",null]].entries())check("conditional_nozzle_"+i,nozzle(c,v)===x);
 // Independently model a UI coalescer; preserve observation age and explicit flush.
 function model(){let epoch=0,fields=new Map,queue=new Map,ready=false;return{
 reset(){epoch++;fields.clear();queue.clear();ready=false;return epoch},
 initial(e,t,p){if(e!==epoch)return false;fields.clear();queue.clear();for(const [k,v] of Object.entries(p))fields.set(k,{v,t});ready=true;return true},
 update(e,t,p){if(e!==epoch||!ready)return false;for(const [k,v] of Object.entries(p))queue.set(k,{v,t});return true},
 flush(e){if(e!==epoch||!ready)return false;for(const [k,v] of queue){if(v.v===null)fields.delete(k);else fields.set(k,v);}queue.clear();return true},
 read(k,t){let x=fields.get(k);return x&&t>=x.t&&t-x.t<=10?{...x,sampleTimeKnown:false}:null}
 }}
 let m=model(),a=m.reset();check("no_initial",!m.update(a,1,{bed:0}));check("initial",m.initial(a,2,{bed:0,air:20}));check("zero",m.read("bed",2).v===0);check("queue",m.update(a,3,{air:21})&&m.read("air",3).v===20);check("explicit_flush",m.flush(a)&&m.read("air",3).v===21);check("unrelated_field_no_refresh",m.read("bed",13)===null&&m.read("air",13).v===21);check("not_sample_age",m.read("air",13).sampleTimeKnown===false);check("null",m.update(a,13,{air:null})&&m.flush(a)&&m.read("air",13)===null);check("silent_expiry",m.read("bed",14)===null);let b=m.reset();check("old_epoch",!m.update(a,15,{bed:25})&&!m.flush(a));check("new_baseline",m.initial(b,0,{bed:20})&&m.read("bed",0).v===20);
 function enclosure(online,speed){return {available:online===true,request:online===true&&Number.isFinite(speed)?speed:null,rpm:null,door:null};}
 for(const [i,[o,s,x]] of [[true,0,0],[true,1,1],[false,1,null],[null,0,null]].entries()){let v=enclosure(o,s);check("enclosure_"+i,v.request===x&&v.rpm===null&&v.door===null);}
 return {schema:1,scope:"Synthetic legacy screen mapping, capability gating and UI observation coalescing; not vendor parser, real transport, actual firmware or heater policy. Clock units synthetic.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases};
}
console.log(JSON.stringify(runTests(),null,2));
