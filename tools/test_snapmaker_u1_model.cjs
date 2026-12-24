#!/usr/bin/env node
// Independent offline observation research only.
function runTests(){
 const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
 const names=["idle","printing","xyz_offset_calibration","bed_leveling","flow_calibration","shaper_calibrate","upgrading","abnormal","screws_tilt_adjust","auto_load","auto_unload","manual_load","park_point_manual_calibration","homing_origin_calibration","stepper_resonance_calibrate"];
 function machine(v){return Number.isInteger(v)&&v>=0&&v<names.length?names[v]:"unknown";}
 names.forEach((n,i)=>check("u1_state_"+i,machine(i)===n));
 for(const v of [-1,15,1.2,"1",null])check("unknown_state_"+v,machine(v)==="unknown");
 const context=(s,j,maintenance)=>maintenance===true?"maintenance":maintenance!==false?"unknown":machine(s)==="printing"&&j==="printing"?"printing_context":machine(s)==="idle"&&j==="standby"?"idle_context":"not_confirmed";
 for(const [i,[s,j,m,ex]] of [[1,"printing",false,"printing_context"],[0,"standby",false,"idle_context"],[1,"paused",false,"not_confirmed"],[7,"printing",false,"not_confirmed"],[6,"printing",false,"not_confirmed"],[1,"printing",true,"maintenance"],[1,"printing",null,"unknown"],[99,"printing",false,"not_confirmed"]].entries())check("context_"+i,context(s,j,m)===ex);
 // All observations are context only; cached receipt cannot establish sample age.
 function model(){let epoch=0,base=false,last=null,fields=new Map;return{
 reset(){epoch++;base=false;last=null;fields.clear();return epoch;},
 update(e,kind,arrival,patch){if(e!==epoch)return "stale";if(!Number.isSafeInteger(arrival)||arrival<0||last!==null&&arrival<last)return "clock";if(kind==="delta"&&!base)return "need_full";if(!["query","delta","cached"].includes(kind))return "unknown";let next=kind==="query"?new Map:new Map(fields);for(const [k,v] of Object.entries(patch)){if(v===null){next.delete(k);continue;}if(typeof v!=="number"||!Number.isFinite(v))return "invalid";if(kind==="cached"){if(!next.has(k))next.set(k,{value:v,received:null});}else next.set(k,{value:v,received:arrival});}fields=next;last=arrival;if(kind==="query")base=true;return "accepted";},
 get(k,t){let x=fields.get(k);return x?{...x,receipt_recent:base&&x.received!==null&&t>=last&&t-x.received<=10,sample_time_known:false}:null}
 }}
 let m=model(),e=m.reset();check("cache_without_baseline",m.update(e,"cached",0,{bed:24})==="accepted"&&!m.get("bed",0).receipt_recent);check("delta_requires_query",m.update(e,"delta",1,{bed:25})==="need_full");check("query_zero",m.update(e,"query",2,{bed:0,air:21})==="accepted"&&m.get("bed",2).value===0);check("sample_age_unknown",!m.get("bed",2).sample_time_known);check("cached_no_refresh",m.update(e,"cached",9,{bed:0})==="accepted"&&m.get("bed",9).received===2);check("delta_no_refresh",m.update(e,"delta",13,{air:22})==="accepted"&&!m.get("bed",13).receipt_recent&&m.get("air",13).receipt_recent);check("explicit_null",m.update(e,"delta",14,{air:null})==="accepted"&&m.get("air",14)===null);check("invalid_atomic",m.update(e,"delta",15,{bed:30,air:"bad"})==="invalid"&&m.get("bed",15).value===0);check("clock_regression",m.update(e,"delta",13,{bed:1})==="clock");check("query_replace",m.update(e,"query",16,{air:20})==="accepted"&&m.get("bed",16)===null);let old=e;e=m.reset();check("epoch_reset",m.get("air",16)===null&&m.update(old,"query",17,{bed:1})==="stale");
 function sensor(x){return x===null||x===undefined?"unavailable":typeof x==="number"&&Number.isFinite(x)?"observed":"invalid";}
 for(const [i,[v,ex]] of [[null,"unavailable"],[undefined,"unavailable"],[0,"observed"],[-1,"observed"],[NaN,"invalid"],["0","invalid"]].entries())check("sensor_"+i,sensor(v)===ex);
 return {schema:1,scope:"Synthetic U1 machine/job context, cache observation and missing-value model. Not actual Moonraker or Klipper parser, transport, heater policy, or hardware. Clock limits synthetic.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases};
}
console.log(JSON.stringify(runTests(),null,2));
