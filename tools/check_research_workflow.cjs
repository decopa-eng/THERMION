#!/usr/bin/env node
"use strict";
function check(w,r,d,paths,mods){
 const errors=[],e=x=>errors.push(x),uniq=x=>Array.isArray(x)&&new Set(x).size===x.length,eq=(a,b)=>uniq(a)&&uniq(b)&&a.length===b.length&&a.every(x=>b.includes(x));
 if(!w||!Array.isArray(w.phases)||!r||r.status!=="ANALYST_NAVIGATION_ONLY"||!Array.isArray(r.entries)||!Array.isArray(r.groups)||!d||!Array.isArray(d.findings)||!Array.isArray(d.components)||!w.research_use)return {errors:["schema"]};
 const ps=w.phases.map(x=>x.id),tasks=w.phases.flatMap(x=>x.tasks),gs=r.groups.map(x=>x.id),ds=d.findings.map(x=>x.id),ids=r.entries.map(x=>x.path),u=w.research_use;
 if(!eq(ids,paths)||ids.length!==r.source_report_count||u.source_report_count!==ids.length)e("coverage");
 if(!uniq(gs)||!eq(ds,Array.from({length:14},(_,i)=>"DF-"+String(i+1).padStart(2,"0"))))e("group/finding identity");
 if(!eq(u.findings,ds)||u.navigation_only!==true||u.independent_handoff_required!==true||d.status!=="ANALYST_ONLY"||d.physical_validation!==false)e("handoff boundary");
 for(const x of [...r.groups,...d.findings])if(!uniq(x.stages)||!x.stages.length||x.stages.some(y=>!ps.includes(y))||!uniq(x.tasks)||!x.tasks.length||x.tasks.some(y=>!tasks.includes(y)))e("bad stage/task "+x.id);
 for(const x of d.findings)if(x.status!=="REVIEW_REQUIRED")e("false acceptance "+x.id);
 const owners=new Map(w.phases.flatMap(p=>p.tasks.map(t=>[t,p.id])));
 for(const x of [...r.groups,...d.findings])if(x.tasks.some(t=>!x.stages.includes(owners.get(t))))e("task owner omitted "+x.id);
 if(w.phases.some(p=>!p.research_groups?.length))e("stage has no research route");
 if(r.entries.some(x=>x.basis==="GENERAL_TRIAGE_REQUIRED"))e("unresolved routing triage");
 for(const x of r.entries){if(!uniq(x.groups)||!x.groups.length||x.groups.some(y=>!gs.includes(y)))e("route "+x.path);if(!/^[0-9a-f]{40}$/.test(x.blob||"")||!Number.isInteger(x.bytes)||x.bytes<0)e("source "+x.path);}
 const cs=d.components.map(x=>x.family+":"+x.id);
 if(cs.length!==27||!uniq(cs)||u.reference_component_count!==27||d.components.filter(x=>x.family==="Breath").length!==13||d.components.filter(x=>x.family==="Core").length!==14)e("component coverage");
 for(const x of d.components)if(!uniq(x.modules)||!x.modules.length||x.modules.some(y=>!mods.includes(y))||!uniq(x.stages)||!x.stages.length||x.stages.some(y=>!ps.includes(y)))e("component route "+x.id);
 for(const p of w.phases)if(!eq(p.research_groups,r.groups.filter(x=>x.stages.includes(p.id)).map(x=>x.id))||!eq(p.dragon_findings,d.findings.filter(x=>x.stages.includes(p.id)).map(x=>x.id)))e("stage crosswalk "+p.id);
 if(!Array.isArray(d.anchors)||d.anchors.length!==36||!uniq(d.anchors.map(x=>x.family+":"+x.path))||d.anchors.some(x=>!/^[0-9a-f]{40}$/.test(x.blob||"")||!x.url?.includes(d.reference_heads[x.family==="Breath"?0:1]?.[1]||"MISSING")))e("source anchors");
 if(!Array.isArray(d.pin_candidates)||d.pin_candidates.length!==15||!uniq(d.pin_candidates.map(x=>x[0]))||!uniq(d.pin_candidates.map(x=>x[1])))e("candidate pin inventory");
 return {errors:[...new Set(errors)],stats:{reports:ids.length,groups:gs.length,findings:ds.length,components:cs.length,anchors:d.anchors?.length,stages:ps.length}};
}
function tests(w,r,d,p,m){
 const clone=x=>JSON.parse(JSON.stringify(x)),cases=[
 ["missing report",(w,r,d)=>r.entries.pop()],["duplicate report",(w,r,d)=>r.entries.push(clone(r.entries[0]))],["unmapped report",(w,r,d)=>r.entries[0].groups=[]],["unknown group",(w,r,d)=>r.entries[0].groups=["unknown"]],["unpinned source",(w,r,d)=>r.entries[0].blob=null],["unknown stage",(w,r,d)=>r.groups[0].stages.push("WF-99")],["unknown task",(w,r,d)=>d.findings[0].tasks.push("THM-WP-NO-01")],["missing finding",(w,r,d)=>d.findings.pop()],["false acceptance",(w,r,d)=>d.findings[0].status="PASS"],["missing component",(w,r,d)=>d.components.pop()],["unknown module",(w,r,d)=>d.components[0].modules.push("thm_unknown")],["missing stage route",(w,r,d)=>w.phases[5].research_groups=[]],["missing DF route",(w,r,d)=>w.phases[5].dragon_findings=[]],["bypass clean-room",(w,r,d)=>w.research_use.independent_handoff_required=false],["navigation promoted",(w,r,d)=>w.research_use.navigation_only=false],["unversioned anchor",(w,r,d)=>d.anchors[0].url="https://github.com/plastikman/DragonBreath/blob/main/docs/HARDWARE.md"],["missing anchor",(w,r,d)=>d.anchors.pop()],["duplicate candidate pad",(w,r,d)=>d.pin_candidates[1][1]=d.pin_candidates[0][1]],["false physical confirmation",(w,r,d)=>d.physical_validation=true],["omitted task owner",(w,r,d)=>{const x=d.findings[0];const owner=w.phases.find(p=>p.tasks.includes(x.tasks[0])).id;x.stages=x.stages.filter(y=>y!==owner);w.phases.find(p=>p.id===owner).dragon_findings=w.phases.find(p=>p.id===owner).dragon_findings.filter(y=>y!==x.id)}],["release research removed",(w,r,d)=>{for(const x of r.groups)x.stages=x.stages.filter(y=>y!=="WF-22");w.phases.find(p=>p.id==="WF-22").research_groups=[]}],["unresolved triage",(w,r,d)=>r.entries[0].basis="GENERAL_TRIAGE_REQUIRED"]];
 const baseline=check(w,r,d,p,m);const negative_cases=cases.map(([name,mut])=>{let a=clone(w),b=clone(r),c=clone(d);mut(a,b,c);let z=check(a,b,c,p,m);return {name,rejected:z.errors.length>0,errors:z.errors.slice(0,3)};});return {baseline,negative_cases,passed:!baseline.errors.length&&negative_cases.every(x=>x.rejected)};
}
if(require.main===module){const fs=require('node:fs'),path=require('node:path'),root=path.join(__dirname,'..');const read=p=>JSON.parse(fs.readFileSync(path.join(root,p),'utf8'));function list(d){return fs.readdirSync(path.join(root,d),{withFileTypes:true}).flatMap(x=>x.isDirectory()?list(d+'/'+x.name):x.isFile()&&x.name.endsWith('.md')?[d+'/'+x.name]:[]);}const p=list('research').filter(x=>x!=='research/RESEARCH-TO-WORKFLOW.md');const r=tests(read('DEVELOPMENT-WORKFLOW.json'),read('research/RESEARCH-TO-WORKFLOW.json'),read('research/agent02/dragon-structure-r027.json'),p,read('spec/MODULE-GRAPH.json').modules.map(x=>x.id));console.log(JSON.stringify(r,null,2));if(!r.passed)process.exitCode=1;}
module.exports={check,tests};
