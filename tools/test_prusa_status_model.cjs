#!/usr/bin/env node
// Independent offline research only.
function runTests(){const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
const own=(o,k)=>Object.prototype.hasOwnProperty.call(o,k);
function obs(p,k){if(!p||!own(p,k))return "missing";let v=p[k];return v===null?"unavailable":typeof v==="number"&&Number.isFinite(v)?"observed":"invalid";}
for(const [i,[p,k,x]] of [[{},"bed","missing"],[{bed:null},"bed","unavailable"],[{bed:0},"bed","observed"],[{bed:-1},"bed","observed"],[{bed:NaN},"bed","invalid"],[{bed:"0"},"bed","invalid"],[null,"bed","missing"]].entries())check("observation_"+i,obs(p,k)===x);
function sourceField(source,field){if(source==="buddy_v1"&&field==="active_nozzle")return "active_tool_only";if(source==="buddy_legacy"&&field==="tool0")return "physical_tool_zero";if(source==="connect"&&field==="chamber")return "separate_provider";return "unknown";}
for(const [i,[s,f,x]] of [["buddy_v1","active_nozzle","active_tool_only"],["buddy_legacy","tool0","physical_tool_zero"],["buddy_v1","chamber","unknown"],["connect","chamber","separate_provider"],["link_bridge","chamber","unknown"],["unknown","active_nozzle","unknown"]].entries())check("source_"+i,sourceField(s,f)===x);
function job(status,body){if(status===204)return "no_job_reported";if(status!==200)return "unavailable";if(!body||!own(body,"job"))return "no_job_field";return body.job&&Number.isInteger(body.job.id)?"job_reported":"invalid";}
for(const [i,[s,b,x]] of [[204,null,"no_job_reported"],[401,null,"unavailable"],[403,null,"unavailable"],[200,{},"no_job_field"],[200,{job:{id:0}},"job_reported"],[200,{job:{id:1}},"job_reported"],[200,{job:null},"invalid"],[200,{job:{id:"1"}},"invalid"],[500,null,"unavailable"]].entries())check("job_"+i,job(s,b)===x);
function storage(v){return Array.isArray(v)?"list":v&&typeof v==="object"?"object":"unknown";}
for(const [i,[v,x]] of [[[],"list"],[{},"object"],[null,"unknown"],["usb","unknown"]].entries())check("storage_"+i,storage(v)===x);
function fresh(received,now){return {receipt_recent:Number.isSafeInteger(received)&&Number.isSafeInteger(now)&&now>=received&&now-received<=10,sample_time_known:false};}
for(const [i,[a,b,x]] of [[0,0,true],[0,10,true],[0,11,false],[2,1,false],[null,0,false]].entries()){let v=fresh(a,b);check("receipt_"+i,v.receipt_recent===x&&!v.sample_time_known);}
return {schema:1,scope:"Independent synthetic source identity, field validity, HTTP job semantics, storage shape and receipt-time predicates. Not a PrusaLink parser, live API or thermal policy.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases};}
console.log(JSON.stringify(runTests(),null,2));
