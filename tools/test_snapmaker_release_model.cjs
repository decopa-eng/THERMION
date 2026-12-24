#!/usr/bin/env node
// Independent offline research only.
function runTests(){let cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
function capability(value){return value===true?"advertised":value===false?"not_advertised":"unknown";}
for(const [i,[v,x]] of [[true,"advertised"],[false,"not_advertised"],[null,"unknown"],[undefined,"unknown"],[0,"unknown"],["1","unknown"]].entries())check("capability_"+i,capability(v)===x);
function versionAgreement(a,b){return a&&b&&typeof a.version==="string"&&a.version.length>0&&Number.isSafeInteger(a.size)&&a.size>0&&a.version===b.version&&a.size===b.size?"metadata_agrees":"unverified";}
const a={version:"sample-1",size:100};for(const [i,[b,x]] of [[a,"metadata_agrees"],[{...a,version:"sample-2"},"unverified"],[{...a,size:101},"unverified"],[null,"unverified"],[{version:"sample-1",size:"100"},"unverified"]].entries())check("version_"+i,versionAgreement(a,b)===x);
function admit({complete,marker,headerIntegrity,payloadIntegrity,identity,result}){return [complete,marker,headerIntegrity,payloadIntegrity,identity,result].every(v=>v===true);}
const good={complete:true,marker:true,headerIntegrity:true,payloadIntegrity:true,identity:true,result:true};check("all_valid",admit(good));for(const k of Object.keys(good)){check("reject_false_"+k,!admit({...good,[k]:false}));check("reject_missing_"+k,!admit({...good,[k]:null}));}
function lifecycle(s){if(s==="disconnected")return "no_observations";if(s==="port_connected")return "transport_only";if(s==="identity_verified")return "await_baseline";if(s==="baseline_verified")return "observation_context";return "unknown";}
for(const [s,v] of [["disconnected","no_observations"],["port_connected","transport_only"],["identity_verified","await_baseline"],["baseline_verified","observation_context"],["future","unknown"]])check("lifecycle_"+s,lifecycle(s)===v);
return {schema:1,scope:"Synthetic capability, version metadata, integrity admission and lifecycle predicates; no protocol decoder, CRC implementation, network or physical control.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases};}
console.log(JSON.stringify(runTests(),null,2));
