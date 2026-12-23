#!/usr/bin/env node
// Independent offline research model; no device/network access.
const fs=require("node:fs");
const path=require("node:path");
function runTests(e){
 const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
 const oldPredicate=(ageMs)=>-ageMs*1000<15000;
 const fresh=(ageMs,cap)=>Number.isSafeInteger(ageMs)&&ageMs>=0&&ageMs<=cap;
 const ages=[0,1,14,15,14999,15000,15001,30000,60000,86400000,-1,-14,-15,-1000];
 const comparisons=ages.map(ageMs=>({ageMs,isolated_observed_predicate:oldPredicate(ageMs),independent_reference:fresh(ageMs,15000)}));
 for(const x of comparisons)check("predicate_"+x.ageMs,x.isolated_observed_predicate===(x.ageMs>-15)&&x.independent_reference===(x.ageMs>=0&&x.ageMs<=15000));
 function model(){
  let session=0,transport=false,identity=null,source=null,baseline=false,fieldTime=null,rx=null,clock=0;
  const clear=()=>{baseline=false;fieldTime=null;rx=null;};
  return {
   discover(){return "candidate";},
   connect(id,path,authorized){session++;clear();clock=0;identity=id;source=path;transport=authorized===true&&(path==="lan"||path==="cloud");return session;},
   disconnect(){transport=false;clear();},
   feed(s,id,path,t,kind,hasField){
    if(!transport||s!==session||id!==identity||path!==source)return "foreign";
    if(!Number.isSafeInteger(t)||t<clock){clear();return "clock_error";}
    clock=t;rx=t;
    if(kind==="bad"){baseline=false;fieldTime=null;return "invalid";}
    if(kind==="other")return "ignored";
    if(kind==="delta"&&!baseline)return "need_full";
    if(kind==="full"){baseline=true;fieldTime=null;}
    if(kind!=="full"&&kind!=="delta")return "invalid_kind";
    if(hasField===true)fieldTime=t;
    return "accepted";
   },
   status(t){
    return {transport,receipt_recent:transport&&rx!==null&&fresh(t-rx,30),baseline,field_fresh:transport&&baseline&&fieldTime!==null&&t>=clock&&fresh(t-fieldTime,10)};
   }
  };
 }
 let m=model();check("discovery_not_ready",m.discover()==="candidate"&&!m.status(0).field_fresh);
 let s=m.connect("synthetic-A","lan",false);check("unauthorized_not_connected",!m.status(0).transport&&m.feed(s,"synthetic-A","lan",1,"full",true)==="foreign");
 s=m.connect("synthetic-A","lan",true);
 check("connected_no_baseline",m.status(0).transport&&!m.status(0).baseline);
 check("delta_without_full",m.feed(s,"synthetic-A","lan",1,"delta",true)==="need_full");
 check("foreign_device",m.feed(s,"synthetic-B","lan",2,"full",true)==="foreign");
 check("foreign_transport",m.feed(s,"synthetic-A","cloud",2,"full",true)==="foreign");
 check("valid_full",m.feed(s,"synthetic-A","lan",2,"full",true)==="accepted"&&m.status(2).field_fresh);
 check("irrelevant_update_not_freshness",m.feed(s,"synthetic-A","lan",13,"other",false)==="ignored"&&m.status(13).receipt_recent&&!m.status(13).field_fresh);
 check("delta_refresh",m.feed(s,"synthetic-A","lan",14,"delta",true)==="accepted"&&m.status(14).field_fresh);
 check("bad_message_invalidates",m.feed(s,"synthetic-A","lan",15,"bad",false)==="invalid"&&m.status(15).receipt_recent&&!m.status(15).field_fresh);
 check("full_without_field",m.feed(s,"synthetic-A","lan",16,"full",false)==="accepted"&&m.status(16).baseline&&!m.status(16).field_fresh);
 check("clock_regression",m.feed(s,"synthetic-A","lan",15,"delta",true)==="clock_error"&&!m.status(16).baseline);
 check("recover_full",m.feed(s,"synthetic-A","lan",17,"full",true)==="accepted");
 check("fresh_boundary",m.status(27).field_fresh&&!m.status(28).field_fresh);
 m.disconnect();check("disconnect",!m.status(28).transport&&!m.status(28).field_fresh);
 const old=s;s=m.connect("synthetic-A","cloud",true);
 check("old_epoch",m.feed(old,"synthetic-A","lan",1,"full",true)==="foreign");
 check("new_path_requires_baseline",m.feed(s,"synthetic-A","cloud",1,"delta",true)==="need_full");
 check("new_path_full",m.feed(s,"synthetic-A","cloud",2,"full",true)==="accepted"&&m.status(2).field_fresh);
 const version=v=>typeof v==="string"&&/^\d{2}(?:\.\d{2}){3}$/.test(v);
 function caps(id,v){if(!version(v))return null;let row=e.compatibility_selected.find(r=>r.id===id);if(!row)return null;let out=[null,null,null];for(let a of row.records){if(a[0]>v)break;for(let i=1;i<4;i++)if(a[i]!==null)out[i-1]=a[i];}return out;}
 const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 for(const id of ["BL-P001","BL-P002"]){for(const [v,ex] of [["00.00.00.00",[false,false,false]],["01.01.00.99",[false,false,false]],["01.01.01.00",[false,false,true]],["01.05.06.04",[false,false,true]],["01.05.06.05",[true,false,true]],["01.05.06.06",[true,true,true]],["01.06.06.00",[true,true,true]]])check(id+"_"+v,eq(caps(id,v),ex));}
 for(const id of ["C11","C12"]){check(id+"_before",eq(caps(id,"01.03.50.00"),[false,false,true]));check(id+"_at",eq(caps(id,"01.03.50.01"),[true,true,true]));}
 check("x1e_base",eq(caps("C13","00.00.00.00"),[true,true,true]));
 for(const id of ["N1","N2S","N9"])check(id+"_base",eq(caps(id,"00.00.00.00"),[true,true,false]));
 for(const v of ["1.5.6.5","01.05.06","01.05.06.05-beta","",null])check("malformed_version_"+v,caps("BL-P001",v)===null);
 check("unknown_model",caps("unknown","01.05.06.05")===null);
 // UTF-8 byte accounting for independently generated JSON strings.
 function bytes(s){let n=0;for(const c of s){let x=c.codePointAt(0);n+=x<128?1:x<2048?2:x<65536?3:4;}return n;}
 const payloads=[0,128,1024,4096,8192,16384].map(n=>{let full=JSON.stringify({print:{command:"push_status",msg:0,chamber_temper:25,gcode_state:"IDLE",irrelevant:"x".repeat(n)}});let projected=JSON.stringify({chamber:25,state:"IDLE"});return {extension_chars:n,full_bytes:bytes(full),projected_json_bytes:bytes(projected)};});
 for(const p of payloads)check("payload_size_"+p.extension_chars,p.full_bytes===payloads[0].full_bytes+p.extension_chars&&p.projected_json_bytes===payloads[0].projected_json_bytes);
 check("utf8_non_ascii",bytes("A\u0130\u4e2d\u{1f600}")===10);
 check("dictionary_count",e.hms_inventory.json.count+e.hms_inventory.png.count+e.hms_inventory.jpg.count===e.hms_inventory.files);
 check("dictionary_bytes",e.hms_inventory.json.bytes+e.hms_inventory.png.bytes+e.hms_inventory.jpg.bytes===e.hms_inventory.bytes);
 return {schema:1,scope:"Synthetic predicates, lifecycle, selected compatibility flags and UTF-8 serialized payload size only; not actual transport, parser allocation, thermal safety or MCU measurements.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases,comparisons,payloads};
}
console.log(JSON.stringify(runTests(JSON.parse(fs.readFileSync(path.join(__dirname,"../research/bambulab-03-evidence.json"),"utf8"))),null,2));
