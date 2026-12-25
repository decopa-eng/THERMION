#!/usr/bin/env node
"use strict";
// Original plan-only validation; no firmware or hardware operations.
function validatePlan(m,backlog,mods){
 const errors=[],err=x=>errors.push(x),valid=x=>Array.isArray(x)&&x.every(y=>typeof y==="string")&&new Set(x).size===x.length,eq=(a,b)=>valid(a)&&valid(b)&&JSON.stringify([...a].sort())===JSON.stringify([...b].sort());
 if(!m||m.schema_version!==1||m.status!=="PLAN_ONLY"||!Array.isArray(m.phases)||!m.policy||!Array.isArray(backlog)||!Array.isArray(mods))return {errors:["schema"]};
 const wanted=Array.from({length:24},(_,i)=>"WF-"+String(i).padStart(2,"0")),ids=m.phases.map(x=>x?.id),by=new Map(m.phases.map(x=>[x?.id,x]));if(!eq(ids,wanted))return {errors:["phase inventory"]};
 const moduleIds=new Set(mods);const allTasks=[];
 for(const x of m.phases){if(!valid(x.requires)||!valid(x.tasks)||!valid(x.ac)||!valid(x.modules)||!x.title||!x.lane||typeof x.exit!=="string"||!x.exit.trim()||typeof x.conditions!=="string"||!x.conditions.trim()){err("phase schema "+x.id);continue;}if(x.requires.some(d=>!by.has(d)||d===x.id))err("bad dependency "+x.id);if(x.modules.some(y=>!moduleIds.has(y)))err("unknown module "+x.id);if(x.ac.some(y=>!/^AC(0[1-9]|1\d|2[0-5])$/.test(y)))err("unknown AC "+x.id);allTasks.push(...x.tasks);}
 if(m.task_count!==342||!eq(allTasks,backlog)||allTasks.length!==342)err("task coverage/duplication");
 const pending=new Set(ids),order=[];while(pending.size){const leaves=[...pending].filter(x=>Array.isArray(by.get(x).requires)&&by.get(x).requires.every(d=>!pending.has(d)));if(!leaves.length){err("cycle");break;}leaves.forEach(x=>{pending.delete(x);order.push(x)});}
 const anc=id=>{const seen=new Set(),stack=[...(by.get(id)?.requires||[])];while(stack.length){const x=stack.pop();if(seen.has(x))continue;seen.add(x);stack.push(...(by.get(x)?.requires||[]));}return seen;};
 const must=(x,d)=>{if(!anc("WF-"+x).has("WF-"+d))err("missing prerequisite "+x+" "+d);};
 for(const x of m.phases.filter(x=>["implementation","integration","optimization","release_preparation","release","acceptance"].includes(x.lane)))must(x.id.slice(3),"02");
 for(const x of ["04","06","07","08","09","10","11","12","13","14","15"])if(anc("WF-"+x).has("WF-16")||anc("WF-"+x).has("WF-17")||anc("WF-"+x).has("WF-18"))err("offline blocked by physical gate "+x);
 for(const [x,d] of [["02","01"],["04","03"],["07","06"],["08","07"],["11","10"],["11","08"],["12","10"],["14","09"],["15","07"],["15","09"],["15","10"],["15","11"],["15","12"],["15","13"],["15","14"],["16","05"],["16","15"],["17","16"],["18","17"],["19","15"],["19","17"],["19","18"],["20","19"],["21","20"],["21","19"],["21","18"],["22","21"]])must(x,d);
 for(const x of ["03","05","23"])if(anc("WF-"+x).has("WF-02"))err("independent research lane blocked "+x);
 if(m.phases.some(x=>x.id!=="WF-23"&&anc(x.id).has("WF-23")))err("conditional research global blocker");
 const pol=m.policy;const fixed={clean_room_gate:"WF-02",research_only:"WF-03",physical_preflight:"WF-16",non_actuating_evidence:"WF-17",thermal_qualification:"WF-18",optimization:"WF-19",frozen_candidate:"WF-20",final_acceptance:"WF-21",publication:"WF-22",conditional:"WF-23"};for(const [k,v] of Object.entries(fixed))if(pol[k]!==v)err("gate role "+k);
 if(pol.no_exclusive_agent!==true||pol.physical_authorization_required!==true||pol.release_exact_accepted_artifact!==true)err("authorization policy");
 const gs=["001","002","003","004","005","010"].map(x=>"THM-OPEN-"+x),ss=Array.from({length:14},(_,i)=>"THM-SAF-"+String(i+1).padStart(3,"0")),acs=Array.from({length:25},(_,i)=>"AC"+String(i+1).padStart(2,"0")),os=["FW-03","FW-04","RAM-03","RAM-04","CPU-03","CPU-04","WIFI-03","WIFI-04"];
 if(!eq(pol.required_release_gates,gs)||!eq(pol.required_safety,ss)||!eq(pol.required_acceptance,acs)||!eq(pol.optimization_open,os))err("required acceptance set");
 if(!eq(by.get("WF-21").tasks.filter(x=>x.startsWith("THM-WP-AC-")),acs.map(x=>"THM-WP-AC-"+x.slice(2))))err("acceptance ownership");
 if(!eq(by.get("WF-23").tasks,Array.from({length:5},(_,i)=>"THM-WP-RES-0"+(i+1))))err("conditional ownership");
 if(!by.get("WF-22").tasks.includes("THM-WP-REL-14")||!by.get("WF-21").tasks.includes("THM-WP-REL-15"))err("release ownership");
 const lanes={"WF-02":"review","WF-03":"research","WF-05":"physical_evidence","WF-16":"physical_review","WF-17":"physical_evidence","WF-18":"physical_evidence","WF-19":"optimization","WF-20":"release_preparation","WF-21":"acceptance","WF-22":"release","WF-23":"conditional"};for(const [k,v] of Object.entries(lanes))if(by.get(k).lane!==v)err("lane "+k);
 return {errors:[...new Set(errors)],stats:{phases:ids.length,task_assignments:allTasks.length,unique_tasks:new Set(allTasks).size,dependency_edges:m.phases.reduce((n,x)=>n+(x.requires?.length||0),0),acyclic:pending.size===0,order}};
}
function testPlan(m,backlog,mods){
 const copy=x=>JSON.parse(JSON.stringify(x)),p=(x,n)=>x.phases.find(y=>y.id==="WF-"+n);
 const cases=[
 ["duplicate task",x=>p(x,"01").tasks.push(p(x,"04").tasks[0])],
 ["missing task",x=>p(x,"08").tasks.pop()],
 ["unknown task",x=>p(x,"08").tasks[0]="THM-WP-NO-01"],
 ["cycle",x=>p(x,"00").requires.push("WF-22")],
 ["unknown predecessor",x=>p(x,"08").requires.push("WF-99")],
 ["implementation before independent admission",x=>p(x,"04").requires=["WF-03"]],
 ["research blocked on admission",x=>p(x,"03").requires.push("WF-02")],
 ["offline waits for physical qualification",x=>p(x,"06").requires.push("WF-17")],
 ["supervisor omitted before thermal policy",x=>p(x,"08").requires=["WF-06"]],
 ["printer omits network",x=>p(x,"11").requires=["WF-08"]],
 ["integration omits update",x=>p(x,"15").requires=p(x,"15").requires.filter(y=>y!=="WF-14")],
 ["bench preflight omits hardware",x=>p(x,"16").requires=["WF-15"]],
 ["thermal qualification bypasses isolated checks",x=>p(x,"18").requires=["WF-16"]],
 ["optimization before baseline",x=>p(x,"19").requires=["WF-15"]],
 ["acceptance before frozen package",x=>p(x,"21").requires=["WF-19"]],
 ["release before acceptance",x=>p(x,"22").requires=["WF-20"]],
 ["conditional archive globally blocks",x=>p(x,"04").requires.push("WF-23")],
 ["missing physical gate",x=>x.policy.required_release_gates.pop()],
 ["missing SAF",x=>x.policy.required_safety.pop()],
 ["missing acceptance domain",x=>x.policy.required_acceptance.pop()],
 ["missing optimization receipt",x=>x.policy.optimization_open.pop()],
 ["artifact substitution allowed",x=>x.policy.release_exact_accepted_artifact=false],
 ["hardware authorization bypass",x=>x.policy.physical_authorization_required=false],
 ["exclusive agent introduced",x=>x.policy.no_exclusive_agent=false],
 ["physical lane mislabeled",x=>p(x,"18").lane="research"],
 ["unknown module",x=>p(x,"08").modules.push("thm_unknown")]
 ];
 const baseline=validatePlan(m,backlog,mods),negative_cases=cases.map(([name,mut])=>{const x=copy(m);mut(x);const r=validatePlan(x,backlog,mods);return {name,rejected:r.errors.length>0,errors:r.errors.slice(0,4)};});
 return {baseline,negative_cases,passed:baseline.errors.length===0&&negative_cases.every(x=>x.rejected)};
}
if(require.main===module){const fs=require("node:fs"),path=require("node:path"),root=path.join(__dirname,"..");const m=JSON.parse(fs.readFileSync(path.join(root,"DEVELOPMENT-WORKFLOW.json"),"utf8"));const b=[...fs.readFileSync(path.join(root,"DEVELOPMENT-BACKLOG.md"),"utf8").matchAll(/^- \[[ xX]\] (THM-WP-[A-Z0-9]+-\d{2}) — /gm)].map(x=>x[1]);const g=JSON.parse(fs.readFileSync(path.join(root,"spec","MODULE-GRAPH.json"),"utf8"));const r=testPlan(m,b,g.modules.map(x=>x.id));console.log(JSON.stringify(r,null,2));if(!r.passed)process.exitCode=1;}
module.exports={validatePlan,testPlan};
