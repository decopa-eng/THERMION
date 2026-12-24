#!/usr/bin/env node
// Independent synthetic model, no device or network access.
function runTests(){
 const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
 const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 // ASCII-only native socket framing demonstrator, not a network implementation.
 function framer(cap=512){let tail="",bad=false;return {feed(s){if(bad)return {status:"closed",messages:[]};let out=[];for(const c of s){if(c==="\x03"){try{const v=JSON.parse(tail);if(v===null||typeof v!=="object"||Array.isArray(v))throw Error("shape");out.push(v);tail="";}catch{bad=true;tail="";return {status:"invalid",messages:out};}}else{if(tail.length>=cap){bad=true;tail="";return {status:"oversize",messages:out};}tail+=c;}}return {status:"ok",messages:out};}}}
 const a={id:7,result:{status:{heater_bed:{temperature:0}},eventtime:100}},b={params:{status:{print_stats:{state:"standby"}},eventtime:101}};
 const wire=JSON.stringify(a)+"\x03"+JSON.stringify(b)+"\x03";
 for(const n of [1,2,3,7,31,127,512]){let p=framer(),out=[];for(let i=0;i<wire.length;i+=n){let x=p.feed(wire.slice(i,i+n));out.push(...x.messages);}check("etx_chunks_"+n,eq(out,[a,b]));}
 let p=framer();check("incomplete_not_published",p.feed(JSON.stringify(a)).messages.length===0);check("terminator_completes",eq(p.feed("\x03").messages,[a]));
 p=framer();check("escaped_etx_not_delimiter",eq(p.feed(JSON.stringify({note:"a\x03b"})+"\x03").messages,[{note:"a\x03b"}]));
 p=framer(8);check("oversize",p.feed("123456789").status==="oversize");check("overflow_latched",p.feed("{}\x03").status==="closed");
 p=framer();check("malformed",p.feed("{\x03").status==="invalid");p=framer();check("non_object",p.feed("[]\x03").status==="invalid");
 function session(){let epoch=0,live=false,baseline=false,remote=null,fields={},pending=new Set;return{
 connect(){epoch++;live=true;baseline=false;remote=null;fields={};pending.clear();return epoch},
 disconnect(){live=false;baseline=false;fields={};pending.clear()},
 request(id){pending.add(id)},
 reply(e,id){if(!live||e!==epoch||!pending.has(id))return false;pending.delete(id);return true},
 update(e,event,kind,patch,arrival){if(!live||e!==epoch)return "foreign";if(!Number.isFinite(event)||!Number.isSafeInteger(arrival)||arrival<0)return "invalid";if(remote!==null&&event<remote)return "old";if(kind==="delta"&&!baseline)return "need_full";if(kind!=="full"&&kind!=="delta")return "invalid";const next=kind==="full"?{}:{...fields};for(const [k,v] of Object.entries(patch)){if(k==="bed"&&(typeof v!=="number"||!Number.isFinite(v)))return "invalid";next[k]={value:v,received:arrival};}fields=next;remote=event;baseline=true;return "accepted"},
 get(k,t){let x=fields[k];return live&&baseline&&x&&t>=x.received&&t-x.received<=10?{...x,sample_time_known:false}:null}
 }}
 let m=session(),e=m.connect();check("delta_before_baseline",m.update(e,100,"delta",{bed:25},0)==="need_full");
 m.request(1);m.request(2);check("out_of_order_response_ids",m.reply(e,2)&&m.reply(e,1));check("duplicate_response",!m.reply(e,1));check("unsolicited_response",!m.reply(e,3));
 check("zero_valid",m.update(e,100,"full",{bed:0,state:"standby"},1)==="accepted"&&m.get("bed",1).value===0);
 check("query_time_not_sample_time",m.get("bed",1).sample_time_known===false);
 check("delta_no_refresh",m.update(e,101,"delta",{state:"printing"},7)==="accepted"&&m.get("bed",7).received===1);
 check("per_field_expiry",m.get("bed",12)===null&&m.get("state",12).value==="printing");
 check("remote_time_regression",m.update(e,99,"delta",{bed:50},12)==="old");
 check("invalid_type",m.update(e,102,"delta",{bed:"25"},13)==="invalid"&&m.get("bed",13)===null);
 check("full_replaces",m.update(e,103,"full",{state:"paused"},14)==="accepted"&&m.get("bed",14)===null);
 m.disconnect();check("disconnect",m.get("state",14)===null);let old=e;e=m.connect();check("prior_epoch",m.update(old,104,"full",{bed:25},1)==="foreign");check("remote_restart_new_epoch",m.update(e,1,"full",{bed:25},2)==="accepted");
 // Independent mathematical checks, not a controller or reproduced vendor execution.
 check("zero_aggregate_truthiness_candidate",!Boolean(0)&&Boolean(0.01));
 check("zero_reference_span_undefined",!Number.isFinite(0/0));
 const normalized=(v,l,h)=>[v,l,h].every(Number.isFinite)&&h>l&&v>=l&&v<=h?(v-l)/(h-l):null;
 for(const [v,l,h,x] of [[0.5,0,1,0.5],[0,0,1,0],[1,0,1,1],[0,0,0,null],[0.5,1,0,null],[2,0,1,null],[NaN,0,1,null]])check("ratio_"+[v,l,h].join("_"),normalized(v,l,h)===x);
 const state=x=>["standby","printing","paused","complete","error","cancelled"].includes(x)?x:"unknown";
 for(const x of ["standby","printing","paused","complete","error","cancelled"])check("print_state_"+x,state(x)===x);
 for(const x of ["Idle","Ready","Printing",null,"future"])check("separate_state_"+String(x),state(x)==="unknown");
 return {schema:1,scope:"Independent synthetic ASCII framing, response correlation, session and observation-age model and mathematical sanity checks; not production parser, real Klipper/Moonraker connection, thermal control or physical validation.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases};
}
console.log(JSON.stringify(runTests(),null,2));
