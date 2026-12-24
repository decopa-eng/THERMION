#!/usr/bin/env node
// Offline metadata research.
function runTests(){const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
const label=x=>typeof x==="string"&&x.length>0?x:"unknown";
for(const [i,[v,x]] of [["BUSY","BUSY"],["IDLE","IDLE"],["PRINTING","PRINTING"],["ATTENTION","ATTENTION"],["FUTURE","FUTURE"],["","unknown"],[null,"unknown"],[0,"unknown"]].entries())check("label_"+i,label(v)===x);
const key=(d,s,i)=>typeof d==="string"&&d.length>0&&typeof s==="string"&&s.length>0&&Number.isSafeInteger(i)&&i>=0?JSON.stringify([d,s,i]):null;
const a=key("A","s1",0);check("zero_id",a!==null);check("same_context",a===key("A","s1",0));check("device_separate",a!==key("B","s1",0));check("session_separate",a!==key("A","s2",0));check("id_separate",a!==key("A","s1",1));for(const [i,v] of [null,-1,1.5,"0",undefined].entries())check("invalid_id_"+i,key("A","s1",v)===null);
const listed=m=>["MK2.5","MK2.5S","MK3","MK3S","MK3S+"].includes(m);
for(const [m,v] of [["MK2.5",true],["MK2.5S",true],["MK3",true],["MK3S",true],["MK3S+",true],["MK4",false],["XL",false],["future",false]])check("bridge_"+m,listed(m)===v);
return {schema:1,scope:"Synthetic read-only job identity, display label and documented model metadata classification. No device or control behavior.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases};}
console.log(JSON.stringify(runTests(),null,2));
