#!/usr/bin/env node
// Independent offline research only.
function runTests(){const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
function context(heads,active){if(!Array.isArray(heads)||!heads.length||!active)return "unknown";let m=heads.filter(h=>h.key===active);if(m.length!==1)return "ambiguous";let h=m[0];return h.state==="normal"&&h.kind==="print"?"printing_capability":h.state==="normal"&&["laser","cnc"].includes(h.kind)?"nonprinting":"unavailable";}
let p={key:"p",kind:"print",state:"normal"},l={key:"l",kind:"laser",state:"normal"},c={key:"c",kind:"cnc",state:"normal"};
for(const [i,[hs,a,v]] of [[[],"p","unknown"],[[p],null,"unknown"],[[p],"p","printing_capability"],[[p,l],"l","nonprinting"],[[c],"c","nonprinting"],[[p,l],"x","ambiguous"],[[p,p],"p","ambiguous"],[[{...p,state:"upgrading"}],"p","unavailable"],[[{...p,state:"unknown"}],"p","unavailable"]].entries())check("active_"+i,context(hs,a)===v);
const rev=x=>!Number.isInteger(x)||x<0||x>255?"unknown":x>=129&&x<=137?"sm2_candidate":"artisan_candidate";
for(const [x,y] of [[128,"artisan_candidate"],[129,"sm2_candidate"],[137,"sm2_candidate"],[138,"artisan_candidate"],[null,"unknown"],[-1,"unknown"],[256,"unknown"],[129.1,"unknown"]])check("rev_"+x,rev(x)===y);
function project(records,allowed){if(!Array.isArray(records)||records.length>8)return null;let out=new Map;for(const r of records){if(!r||!allowed.includes(r.key)||out.has(r.key)||typeof r.value!=="number"||!Number.isFinite(r.value))return null;out.set(r.key,r.value);}return Object.fromEntries(out);}
const allowed=["bed0","bed1","nozzle0","nozzle1","air","board","drybox"];
for(const [i,[rs,ex]] of [[[],{}],[[{key:"bed0",value:0}],{bed0:0}],[[{key:"bed1",value:20}],{bed1:20}],[[{key:"nozzle1",value:20}],{nozzle1:20}],[[{key:"board",value:20},{key:"drybox",value:30}],{board:20,drybox:30}],[[{key:"bed0",value:0},{key:"bed0",value:1}],null],[[{key:"bad",value:0}],null],[[{key:"air",value:NaN}],null],[[{key:"air",value:"20"}],null]].entries())check("projection_"+i,JSON.stringify(project(rs,allowed))===JSON.stringify(ex));
let a=project([{key:"bed1",value:20},{key:"drybox",value:25},{key:"board",value:30}],allowed);check("no_air_inference",!Object.prototype.hasOwnProperty.call(a,"air"));check("no_primary_inference",!Object.prototype.hasOwnProperty.call(a,"bed0"));
for(const [i,[r,s,d,x]] of [[0,true,true,true],[1,true,true,false],[null,true,true,false],[0,false,true,false],[0,true,false,false],[0,null,true,false]].entries())check("result_"+i,(r===0&&s===true&&d===true)===x);
return {schema:1,scope:"Synthetic active toolhead, metadata revision boundary, observation identity and result checks only; no protocol implementation or physical control.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases};}
console.log(JSON.stringify(runTests(),null,2));
