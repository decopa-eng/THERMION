#!/usr/bin/env node
// Independent offline research, no network/device I/O.
function runTests(){
 const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
 const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 // Synthetic interpretation of observed internal report shape; no bus or device I/O.
 function tempReport(b){if(!Array.isArray(b)||b.length!==4||b.some(x=>!Number.isInteger(x)||x<0||x>255))return null;const s=x=>x>=32768?x-65536:x;return {current:s(b[0]*256+b[1])/10,target:s(b[2]*256+b[3]),sample_time_known:false};}
 for(const [i,[b,c,t]] of [[[0,0,0,0],0,0],[[0,250,0,25],25,25],[[255,246,255,255],-1,-1],[[128,0,127,255],-3276.8,32767],[[127,255,128,0],3276.7,-32768]].entries())check("internal_report_"+i,eq(tempReport(b),{current:c,target:t,sample_time_known:false}));
 for(const [i,b] of [[],[0,0,0],[0,0,0,0,0],[256,0,0,0],[-1,0,0,0],[0.5,0,0,0],null].entries())check("invalid_report_"+i,tempReport(b)===null);
 const tsNext=x=>(x+1)%65535,javaNext=x=>(x+1)%65536;
 for(const [i,[x,t,j]] of [[0,1,1],[65533,65534,65534],[65534,0,65535]].entries())check("sequence_comparison_"+i,tsNext(x)===t&&javaNext(x)===j);
 check("java_last_wrap",javaNext(65535)===0);
 // Abstract discovery gating. Candidate metadata never authorizes any actuation.
 function candidate({shape,peer,matched,authorized,baseline}){if(shape!==true)return "invalid";if(peer!==true||matched!==true)return "candidate";if(authorized!==true)return "identified";return baseline===true?"observation_context":"connected";}
 const base={shape:true,peer:true,matched:true,authorized:true,baseline:true};
 for(const [i,[patch,expected]] of [[{},"observation_context"],[{shape:false},"invalid"],[{peer:false},"candidate"],[{matched:false},"candidate"],[{authorized:false},"identified"],[{baseline:false},"connected"]].entries())check("discovery_"+i,candidate({...base,...patch})===expected);
 // Observation labels only; no door or thermal output policy.
 function door(a,b,fresh){if(fresh!==true)return "unknown";if(a===true||b===true)return "open_observed";if(a===false&&b===false)return "closed_observed";return "unknown";}
 for(const [i,[a,b,f,ex]] of [[false,false,true,"closed_observed"],[true,false,true,"open_observed"],[false,true,true,"open_observed"],[true,true,true,"open_observed"],[null,false,true,"unknown"],[false,null,true,"unknown"],[null,true,true,"open_observed"],[false,false,false,"unknown"],[0,0,true,"unknown"]].entries())check("door_"+i,door(a,b,f)===ex);
 function fan({requested,observed,age,starting}){if(starting===true)return "startup_unknown";if(!Number.isFinite(observed)||observed<0||!Number.isFinite(age)||age<0||age>10)return "unknown";if(requested!==true)return "observation_only";return observed===0?"no_rotation_observed":"rotation_observed";}
 for(const [i,[r,o,a,s,ex]] of [[true,null,1,true,"startup_unknown"],[true,null,1,false,"unknown"],[true,0,1,false,"no_rotation_observed"],[true,1,1,false,"rotation_observed"],[true,1,11,false,"unknown"],[false,1,1,false,"observation_only"],[true,-1,1,false,"unknown"]].entries())check("fan_"+i,fan({requested:r,observed:o,age:a,starting:s})===ex);
 return {schema:1,scope:"Synthetic internal report shape, arithmetic, identity and observation checks. Not vendor parser, command, bus, network, control policy, physical validation or actual temperature range. Clock units synthetic.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases};
}
console.log(JSON.stringify(runTests(),null,2));
