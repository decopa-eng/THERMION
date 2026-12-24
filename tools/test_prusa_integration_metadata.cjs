#!/usr/bin/env node
// Offline display metadata research.
function runTests(){const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
const id=(server,device,head)=>[server,device,head].every(v=>typeof v==="string"&&v.length>0)?JSON.stringify([server,device,head]):null;
const a=id("serverA","printerA","0");check("valid",a!==null);check("same",a===id("serverA","printerA","0"));check("server",a!==id("serverB","printerA","0"));check("device",a!==id("serverA","printerB","0"));check("head",a!==id("serverA","printerA","1"));check("missing",id("","printerA","0")===null);
function source(s){return ({direct:"direct_printer",bridge:"legacy_bridge",server:"fleet_server"})[s]??"unknown";}
for(const [s,v] of [["direct","direct_printer"],["bridge","legacy_bridge"],["server","fleet_server"],["future","unknown"]])check("provider_"+s,source(s)===v);
function display(v){return v===undefined?"missing":v===null?"unavailable":typeof v==="number"&&Number.isFinite(v)?"numeric":"invalid";}
for(const [i,[v,x]] of [[undefined,"missing"],[null,"unavailable"],[0,"numeric"],[25,"numeric"],[false,"invalid"],["25","invalid"],[NaN,"invalid"],[Infinity,"invalid"]].entries())check("display_"+i,display(v)===x);
function headLabel(v){return v==="reported"?"reported":v==="fallback"?"display_fallback":"unknown";}
for(const [v,x] of [["reported","reported"],["fallback","display_fallback"],["missing","unknown"]])check("head_label_"+v,headLabel(v)===x);
return {schema:1,scope:"Synthetic source identity and display metadata checks only; no protocol implementation, device access or control.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases};}
console.log(JSON.stringify(runTests(),null,2));
