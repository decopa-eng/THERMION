#!/usr/bin/env node
// Offline display metadata research.
function runTests(){const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
const own=(o,k)=>o!=null&&Object.prototype.hasOwnProperty.call(o,k);
function numberField(o,k){if(!own(o,k))return {kind:"absent"};const v=o[k];if(v===null)return {kind:"null"};return typeof v==="number"&&Number.isFinite(v)?{kind:"number",v}:{kind:"invalid"};}
for(const [i,[o,kind]] of [[{},"absent"],[{x:null},"null"],[{x:0},"number"],[{x:20},"number"],[{x:-1},"number"],[{x:"0"},"invalid"],[{x:false},"invalid"],[{x:NaN},"invalid"]].entries())check("field_"+i,numberField(o,"x").kind===kind);
function displayProgress(o){const x=numberField(o,"progress");return x.kind==="number"&&x.v>=0&&x.v<=100?x.v:null;}
for(const [i,[o,v]] of [[{},null],[{progress:null},null],[{progress:0},0],[{progress:100},100],[{progress:100.01},null],[{progress:-1},null],[{progress:"0"},null]].entries())check("progress_"+i,displayProgress(o)===v);
function identity(version){return version==="master pinned"?"selected_virtual_tool":["v6.0.0","v6.2.0","v6.3.0","v6.4.0"].includes(version)?"active_hotend":"unknown";}
for(const [v,x] of [["v6.0.0","active_hotend"],["v6.2.0","active_hotend"],["v6.3.0","active_hotend"],["v6.4.0","active_hotend"],["master pinned","selected_virtual_tool"],["v9.0.0","unknown"]])check("flow_"+v,identity(v)===x);
function connection(o){return !own(o,"ok")?"not_reported":o.ok===true?"reported_ok":o.ok===false?"reported_error":"unknown";}
for(const [i,[o,x]] of [[{},"not_reported"],[{ok:true},"reported_ok"],[{ok:false},"reported_error"],[{ok:null},"unknown"],[{ok:0},"unknown"]].entries())check("connection_"+i,connection(o)===x);
return {schema:1,scope:"Synthetic display metadata and optional status field classification; no vendor parser, live API or device control.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases};}
console.log(JSON.stringify(runTests(),null,2));
