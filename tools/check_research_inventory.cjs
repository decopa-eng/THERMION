"use strict";
// Shared exact path partition. Supplements are visible but unadmitted;
// no content, task, or source-route acceptance is implied.
const fs=require("node:fs"),path=require("node:path"),cp=require("node:child_process");
const NAV="research/RESEARCH-TO-WORKFLOW.md";
function partition(snapshot,paths,indexedPaths){
 const errors=[],historical=new Set(indexedPaths),allowed=new Set(historical);
 if(historical.has(NAV))errors.push("navigation indexed twice");
 historical.add(NAV);allowed.add(NAV);
 const additions=snapshot.post_snapshot_additions??[];
 if(!Array.isArray(additions))return {errors:["invalid research supplements"],historical:[],supplements:[]};
 for(const item of additions){
  if(!item||typeof item.path!=="string"||!item.path.startsWith("research/")||
     path.posix.normalize(item.path)!==item.path||allowed.has(item.path)||
     !/^[0-9a-f]{40}$/.test(item.first_commit??"")||
     item.scope!=="UNADMITTED_POST_SNAPSHOT_SUPPLEMENT"){
   errors.push("invalid research supplement");continue;
  }
  allowed.add(item.path);
 }
 const actual=new Set([...paths].filter(x=>x.startsWith("research/")));
 if(historical.size!==snapshot.tracked_files||
    allowed.size!==snapshot.tracked_files+additions.length||
    actual.size!==allowed.size||[...allowed].some(x=>!actual.has(x)))
  errors.push("research tree identity mismatch");
 return {errors,historical:[...historical].sort(),supplements:additions.map(x=>x?.path)};
}
function load(root){
 const read=p=>JSON.parse(fs.readFileSync(path.join(root,p),"utf8"));
 const m=read("CURRENT-PROJECT.json"),r=read(m.workflow_verification.receipt),snap=m.research_snapshot;
 const indexed=[];
 for(const shard of r.index_shards){
  if(shard.kind!=="reports"&&shard.kind!=="artifacts")continue;
  const q=read(shard.path);
  if(q.tested_commit!==snap.tested_commit||q.records.length!==shard.records)
   throw Error("research shard identity "+shard.path);
  indexed.push(...q.records.map(x=>x[0]));
 }
 if(indexed.length!==snap.reports+snap.supporting_files||new Set(indexed).size!==indexed.length)
  throw Error("historical research index identity");
 const paths=cp.execFileSync("git",["ls-files","-z","research"],{cwd:root}).toString("utf8").split("\0").filter(Boolean);
 const result=partition(snap,paths,indexed);
 if(result.errors.length)throw Error(result.errors.join("; "));
 return result;
}
module.exports={partition,load,NAV};
