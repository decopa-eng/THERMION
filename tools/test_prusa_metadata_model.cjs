#!/usr/bin/env node
// Offline metadata classification research.
function runTests(){
const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
function label(reported,profile){if(typeof reported!=="string"||!reported.trim())return null;return {reported,profile:typeof profile==="string"&&profile?profile:null};}
for(const [i,[r,p,x]] of [["XLP","XL","XL"],["3.1.1","XL","XL"],["CoreOne_INDX","COREONE", "COREONE"],["future",null,null],["MINI","MINI","MINI"]].entries()){let y=label(r,p);check("label_"+i,y.reported===r&&y.profile===x);}
check("invalid_label",label("", "XL")===null);
function kind(id){if(typeof id!=="string"||! /^(0|[1-9][0-9]*)(\.(0|[1-9][0-9]*))*$/.test(id))return "invalid";return id.includes(".")?"slot":"head";}
for(const [i,[x,y]] of [["0","head"],["1","head"],["10","head"],["0.2","slot"],["1.2.3","slot"],["00","invalid"],["0.","invalid"],["-1","invalid"],[null,"invalid"]].entries())check("identity_"+i,kind(x)===y);
function present(o,k){return !Object.prototype.hasOwnProperty.call(o,k)?"unknown":o[k]===null?"unavailable":o[k]===false?"false":o[k]===0?"zero":"value";}
for(const [i,[o,x]] of [[{},"unknown"],[{x:null},"unavailable"],[{x:false},"false"],[{x:0},"zero"],[{x:1},"value"]].entries())check("metadata_"+i,present(o,"x")===x);
return {schema:1,scope:"Synthetic display metadata and identity classification only; not a protocol parser or device control.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases};
}
console.log(JSON.stringify(runTests(),null,2));
