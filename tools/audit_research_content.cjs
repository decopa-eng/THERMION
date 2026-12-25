#!/usr/bin/env node
"use strict";
const fs=require("node:fs"),path=require("node:path"),cp=require("node:child_process"),crypto=require("node:crypto");
const root=path.join(__dirname,"..");
const read=p=>JSON.parse(fs.readFileSync(path.join(root,p),"utf8"));
const unique=a=>[...new Set(a)];
const same=(a,b)=>Array.isArray(a)&&Array.isArray(b)&&unique(a).length===a.length&&a.length===b.length&&a.every(x=>b.includes(x));
function validate(w,m,graph,backlog,cross,d){
 const e=[],err=x=>e.push(x),owners=new Map(w.phases.flatMap(p=>p.tasks.map(t=>[t,p.id]))),ids=backlog.map(x=>x.id),sources=m.source_packages.map(x=>x.id),mods=graph.modules.map(x=>x.id),acs=cross.acceptance.map(x=>x.id);
 if(m.status!=="ANALYST_APPLICATION_PLAN"||w.research_use.application_requires_independent_review!==true)err("handoff boundary");
 if(!same(m.tasks.map(x=>x.id),ids)||ids.length!==342||m.task_count!==342||w.research_use.task_application_count!==342)err("task coverage");
 if(sources.length!==98||unique(sources).length!==98||m.source_package_count!==98)err("source package coverage");
 const required=[...Array.from({length:12},(_,i)=>"A00-"+String.fromCharCode(65+i)),...Array.from({length:12},(_,i)=>"A99-W"+String(i+1).padStart(2,"0")),...Array.from({length:12},(_,i)=>"A98-RP"+String(i+1).padStart(2,"0")),...acs.map(x=>"A02-"+x),...cross.provider_principles.map(x=>x.id),...cross.optimization.map(x=>x.id),...d.findings.map(x=>x.id),"MASTER","A01-BAMBU","A01-KLIPPER","A01-SNAPMAKER","A01-PRUSA"];
 if(!same(sources,required))err("source identity");
 for(const s of m.source_packages)if(!s.source?.startsWith("research/")||!s.anchor||s.domains.some(x=>!acs.includes(x))||s.explicit_tasks?.some(x=>!ids.includes(x)))err("source route "+s.id);
 for(const t of m.tasks){
  const b=backlog.find(x=>x.id===t.id);
  if(!b||b.title!==t.title||owners.get(t.id)!==t.stage)err("task identity "+t.id);
  if(t.state!=="REVIEW_REQUIRED"||!t.evidence_required?.trim())err("task review/evidence "+t.id);
  if(!t.domains.length||!t.module_candidates.length||!t.research_sources.length||t.domains.some(x=>!acs.includes(x))||t.module_candidates.some(x=>!mods.includes(x))||t.research_sources.some(x=>!sources.includes(x)))err("task route "+t.id);
  if(!t.research_sources.includes("MASTER"))err("missing unified source "+t.id);
  for(const s of m.source_packages.filter(x=>x.explicit_tasks?.includes(t.id)))if(!t.research_sources.includes(s.id))err("explicit source omitted "+t.id+" "+s.id);
 }
 if(!same(unique(m.tasks.flatMap(t=>t.module_candidates)),mods))err("module coverage");
 if(!same(unique(m.tasks.flatMap(t=>t.domains)),acs))err("domain coverage");
 if(!same(unique(m.tasks.flatMap(t=>t.research_sources)),sources))err("source usage");
 for(const p of w.phases)if(!same(p.research_application_tasks,m.tasks.filter(t=>t.stage===p.id).map(t=>t.id)))err("stage application "+p.id);
 for(const [n,id,mod] of [["02","BAMBU","bambu"],["03","KLIPPER","klipper"],["04","SNAPMAKER","snapmaker"],["05","PRUSA","prusa"]]){const t=m.tasks.find(x=>x.id==="THM-WP-INT-"+n);if(!t?.research_sources.includes("A01-"+id)||!t.module_candidates.includes("thm_printer_"+mod)||t.conditional!==true)err("provider explicit scope "+id);}
 return unique(e);
}
function negativeTests(w,m,g,b,c,d){
 const clone=x=>JSON.parse(JSON.stringify(x)),cases=[
 ["missing task",(w,m)=>m.tasks.pop()],["duplicate task",(w,m)=>m.tasks.push(clone(m.tasks[0]))],["invalid owner",(w,m)=>m.tasks[0].stage="WF-22"],["invalid domain",(w,m)=>m.tasks[0].domains=["AC99"]],["invalid module",(w,m)=>m.tasks[0].module_candidates=["bad"]],["missing source",(w,m)=>m.tasks[0].research_sources=[]],["invented evidence completion",(w,m)=>m.tasks[0].state="PASS"],["missing evidence",(w,m)=>m.tasks[0].evidence_required=""],["omitted agent package",(w,m)=>m.source_packages.pop()],["missing stage list",(w,m)=>w.phases.find(x=>x.tasks.length).research_application_tasks=[]],["bypass independent review",(w,m)=>w.research_use.application_requires_independent_review=false],["missing provider module",(w,m)=>m.tasks.find(x=>x.id==="THM-WP-INT-02").module_candidates=[]],["provider unconditional",(w,m)=>m.tasks.find(x=>x.id==="THM-WP-INT-02").conditional=false],["omitted explicit dragon source",(w,m)=>{const t=m.tasks.find(x=>x.research_sources.includes("DF-01"));t.research_sources=t.research_sources.filter(x=>x!=="DF-01");}]];
 const baseline=validate(w,m,g,b,c,d);const results=cases.map(([name,mut])=>{const a=clone(w),z=clone(m);mut(a,z);return {name,rejected:validate(a,z,g,b,c,d).length>0};});
 return {baseline,negative_cases:results,passed:baseline.length===0&&results.every(x=>x.rejected)};
}
function audit(w,m,inv,policy,files,readBytes){
 const known=new Set(files),rules=policy.rules.map(x=>({...x,re:new RegExp(x.pattern,"i")})),reports=[],artifactOwners=new Map(),reportSet=new Set(inv.entries.map(x=>x.path)),lookup=new Map(inv.entries.map(x=>[x.path,x])),byBase=new Map();
 for(const p of files){const b=path.posix.basename(p);if(!byBase.has(b))byBase.set(b,[]);byBase.get(b).push(p);}
 function linked(from,to){if(!artifactOwners.has(to))artifactOwners.set(to,new Set());artifactOwners.get(to).add(from);}
 function resolve(from,target){let x=target.trim().replace(/^<|>$/g,"").split("#")[0].split("?")[0];try{x=decodeURIComponent(x);}catch{}if(!x)return null;const gh=x.match(/github\.com\/decopa-eng\/THERMION\/(?:blob|raw)\/[^/]+\/(research\/[^\s]+)/i);if(gh)x=gh[1];else if(/^https?:\/\//i.test(x))return null;else if(!x.startsWith("research/"))x=path.posix.normalize(path.posix.join(path.posix.dirname(from),x));return known.has(x)?x:null;}
 for(const p of [...reportSet].sort()){
  if(!known.has(p))throw Error("missing report "+p);
  const bytes=readBytes(p),lines=bytes.toString("utf8").split(/\r?\n/),prior=lookup.get(p);
  const headings=lines.map((v,i)=>({v,i})).filter(x=>/^#{1,5}\s/.test(x.v));
  const anchors=[],groups=[],bodySignals=[];
  for(const r of rules){
   const h=headings.filter(x=>r.re.test(x.v));let body=[];
   if(!h.length)body=lines.map((v,i)=>({v,i})).filter(x=>x.v.length>=24&&x.v.length<=1500&&!/^\s*(?:https?:\/\/|\[|\||\x60\x60\x60)/.test(x.v)&&r.re.test(x.v)).slice(0,2);
   if(h.length||body.length){groups.push(r.id);const a=h[0]||body[0];anchors.push({group:r.id,line:a.i+1,basis:h.length?"HEADING":"BODY_SIGNAL"});}
  }
  // Exact links only; basename fallback is separately labelled, never proof of use.
  for(const line of lines){for(const hit of line.matchAll(/\]\(([^)\n]+)\)|<(https?:\/\/[^>\s]+)>/g)){const to=resolve(p,hit[1]||hit[2]);if(to&&to!==p)linked(p,to);}}
  const ids=unique((bytes.toString("utf8").match(/\b(?:THM-[A-Z][A-Z0-9-]*-\d{2,4}|AC(?:0[1-9]|1\d|2[0-5])|A01-ORTAK-\d{2}|DF-\d{2}|RP\d{2}|(?:FW|RAM|CPU|WIFI)-0[1-4])\b/g)||[])).sort();
  // Distinguish prior subject routing from incidental content. Neither is independent admission.
  const corroborated=prior.groups.filter(x=>groups.includes(x)),unconfirmed=prior.groups.filter(x=>!groups.includes(x)),context=groups.filter(x=>!prior.groups.includes(x));
  const routeGroups=inv.groups.filter(x=>prior.groups.includes(x.id));
  const routeStages=unique(routeGroups.flatMap(x=>x.stages)),representatives=unique(routeGroups.flatMap(x=>x.tasks));
  const domains=unique(rules.filter(r=>prior.groups.includes(r.id)).flatMap(r=>r.domains));
  const directPackages=m.source_packages.filter(x=>x.source===p);
  const directPackageIds=directPackages.map(x=>x.id);
  const tasks=m.tasks.filter(t=>representatives.includes(t.id)|| (routeStages.includes(t.stage)&&t.domains.some(x=>domains.includes(x)))||t.research_sources.some(x=>directPackageIds.includes(x))).map(t=>t.id);
  const stages=unique([...routeStages,...tasks.map(id=>m.tasks.find(t=>t.id===id).stage)]).sort();
  reports.push({path:p,sha256:crypto.createHash("sha256").update(bytes).digest("hex"),bytes:bytes.length,lines:lines.length,groups:prior.groups,content_groups:groups,corroborated_groups:corroborated,unconfirmed_groups:unconfirmed,context_groups:context,anchors,explicit_ids:ids,domain_candidates:domains,source_package_ids:directPackageIds,task_candidates:tasks,stage_candidates:stages,status:"REVIEW_REQUIRED"});
 }
 const byReport=new Map(reports.map(x=>[x.path,x])),artifacts=[];
 for(const p of files.filter(x=>!reportSet.has(x)&&!policy.report_exclusion.includes(x)).sort()){
  const bytes=readBytes(p);let owners=[...(artifactOwners.get(p)||[])].filter(x=>reportSet.has(x)),basis="EXPLICIT_REPORT_LINK";
  if(!owners.length){const stem=path.posix.basename(p).replace(/\.[^.]+$/,"");const exact=byBase.get(stem+".md")||[];owners=exact.filter(x=>reportSet.has(x)&&path.posix.dirname(x)===path.posix.dirname(p));basis="SAME_STEM_CANDIDATE";}
  if(!owners.length){const dir=path.posix.dirname(p);owners=reports.filter(x=>path.posix.dirname(x.path)===dir&&/CONSOLIDATED-RESEARCH\.md|RESEARCH-MASTER\.md|README\.md|primary-catalogue\.md$/.test(x.path)).map(x=>x.path);basis="CATALOGUE_REVIEW_REQUIRED";}
  if(!owners.length){owners=["research/CONSOLIDATED-RESEARCH.md"];basis="UNIFIED_CATALOGUE_TRIAGE";}
  artifacts.push({path:p,sha256:crypto.createHash("sha256").update(bytes).digest("hex"),bytes:bytes.length,report_candidates:unique(owners).sort(),basis,status:"REVIEW_REQUIRED"});
 }
 const summary={reports:reports.length,content_scanned:reports.filter(x=>x.content_groups.length).length,report_lines:reports.reduce((n,x)=>n+x.lines,0),report_bytes:reports.reduce((n,x)=>n+x.bytes,0),content_anchor_count:reports.reduce((n,x)=>n+x.anchors.length,0),explicit_id_occurrences:reports.reduce((n,x)=>n+x.explicit_ids.length,0),artifacts:artifacts.length,tracked_research_files:files.length,excluded_navigation:files.filter(x=>policy.report_exclusion.includes(x)).length,artifact_basis:Object.fromEntries(unique(artifacts.map(x=>x.basis)).map(k=>[k,artifacts.filter(x=>x.basis===k).length]))};
 return {summary,reports,artifacts};
}
function routeFixture(){
 const files=["research/example.md","research/sample.json","research/unlinked.json"];
 const raw={"research/example.md":"# Prusa observations\n\nThe hardware safety disclaimer mentions GPIO and heater.\n\n[fixture](sample.json)\n","research/sample.json":"{}","research/unlinked.json":"{}"};
 const w={phases:[]},m={tasks:[{id:"printer_task",stage:"WF-11",domains:["AC12"],research_sources:[]},{id:"hardware_task",stage:"WF-05",domains:["AC01"],research_sources:[]}],source_packages:[]};
 const inv={entries:[{path:files[0],groups:["printer"]}],groups:[{id:"printer",stages:["WF-11"],tasks:["printer_task"]}]};
 const policy={rules:[{id:"printer",domains:["AC12"],pattern:"Prusa"},{id:"hardware",domains:["AC01"],pattern:"GPIO"}],report_exclusion:[]};
 const a=audit(w,m,inv,policy,files,p=>Buffer.from(raw[p]));
 return {context_only:a.reports[0].context_groups.includes("hardware")&&!a.reports[0].task_candidates.includes("hardware_task"),direct_link:a.artifacts.find(x=>x.path===files[1]).basis==="EXPLICIT_REPORT_LINK",unlinked_not_promoted:a.artifacts.find(x=>x.path===files[2]).basis==="UNIFIED_CATALOGUE_TRIAGE",preserved_subject:a.reports[0].task_candidates.includes("printer_task")};
}
if(require.main===module){
 const w=read("DEVELOPMENT-WORKFLOW.json"),m=read("spec/RESEARCH-APPLICATION.json"),g=read("spec/MODULE-GRAPH.json"),c=read("spec/MODULAR-RESEARCH-CROSSWALK.json"),d=read("research/agent02/dragon-structure-r027.json"),inv=read("research/RESEARCH-TO-WORKFLOW.json"),pol=read("spec/RESEARCH-CONTENT-POLICY.json");
 const backlog=[...fs.readFileSync(path.join(root,"DEVELOPMENT-BACKLOG.md"),"utf8").matchAll(/^- \[[ xX]\] (THM-WP-[A-Z0-9]+-\d{2}) — (.+)$/gm)].map(x=>({id:x[1],title:x[2]}));
 const fixture=routeFixture();console.log("THERMION_ROUTE_FIXTURE "+JSON.stringify(fixture));if(Object.values(fixture).some(x=>x!==true))throw Error("route fixture failed");
 const test=negativeTests(w,m,g,backlog,c,d);console.log(JSON.stringify(test));if(!test.passed)process.exitCode=1;
 for(const s of m.source_packages)if(!fs.existsSync(path.join(root,s.source)))throw Error("source file missing "+s.id);
 const inventory=require("./check_research_inventory.cjs").load(root);
 const files=inventory.historical;
 const admittedPaths=new Set(files);
 for(const source of m.source_packages)if(!admittedPaths.has(source.source))throw Error("unadmitted source route "+source.id);
 console.log("THERMION_RESEARCH_SUPPLEMENTS "+JSON.stringify({unadmitted:inventory.supplements}));
 const result=audit(w,m,inv,pol,files,p=>fs.readFileSync(path.join(root,p)));
 if(result.reports.length!==inv.source_report_count||result.summary.content_scanned!==result.reports.length||result.reports.some(x=>!x.anchors.length||!x.task_candidates.length)||result.summary.tracked_research_files!==result.summary.reports+result.summary.artifacts+result.summary.excluded_navigation)throw Error("content coverage mismatch "+JSON.stringify(result.summary));
 console.log("THERMION_CONTENT_SUMMARY "+JSON.stringify(result.summary));
 const out=process.argv[2];if(out){fs.mkdirSync(path.dirname(out),{recursive:true});fs.writeFileSync(out,JSON.stringify(result,null,2)+"\n");}
 // Compact content-index receipt, one report per line; no raw source text.
 for(const x of result.reports)console.log("THERMION_REPORT "+JSON.stringify([x.path,x.sha256,x.bytes,x.lines,x.groups,x.corroborated_groups,x.unconfirmed_groups,x.context_groups,x.anchors.map(a=>[a.group,a.line,a.basis]),x.explicit_ids,x.source_package_ids,x.stage_candidates,x.task_candidates]));
 for(const x of result.artifacts)console.log("THERMION_ARTIFACT "+JSON.stringify([x.path,x.sha256,x.bytes,x.report_candidates,x.basis]));
 const sourceAnchors=m.source_packages.map(s=>{const lines=fs.readFileSync(path.join(root,s.source),"utf8").split(/\r?\n/);const lower=s.anchor.toLowerCase();let line=lines.findIndex(x=>/^#{1,6}\s/.test(x)&&x.toLowerCase().includes(lower));if(line<0)line=lines.findIndex(x=>x.toLowerCase().includes(lower));return [s.id,s.source,line+1,s.anchor];});
 for(const x of sourceAnchors)console.log("THERMION_PACKAGE "+JSON.stringify(x));
 console.log("THERMION_ROUTE_SUMMARY "+JSON.stringify({corroborated_groups:result.reports.reduce((n,x)=>n+x.corroborated_groups.length,0),unconfirmed_groups:result.reports.reduce((n,x)=>n+x.unconfirmed_groups.length,0),context_groups:result.reports.reduce((n,x)=>n+x.context_groups.length,0),packages_anchored:sourceAnchors.filter(x=>x[2]>0).length,packages_total:sourceAnchors.length}));
}
module.exports={validate,negativeTests,audit};
