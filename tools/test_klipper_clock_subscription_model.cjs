#!/usr/bin/env node
// Synthetic research only; no device or network access.
function runTests(){
 const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
 const MOD=4294967296,HALF=2147483648;
 // Independent arithmetic contract: reject ambiguous half range and non-integer words.
 function distance(a,b){if(![a,b].every(x=>Number.isInteger(x)&&x>=0&&x<MOD))return null;let d=(b-a+MOD)%MOD;return d===HALF?null:d<HALF?d:d-MOD;}
 for(const [a,b,d] of [[0,0,0],[0,1,1],[1,0,-1],[MOD-1,0,1],[0,MOD-1,-1],[MOD-10,10,20],[10,MOD-10,-20],[0,HALF,null],[HALF,0,null],[0,HALF-1,HALF-1],[0,HALF+1,1-HALF],[-1,0,null],[MOD,0,null],[0,1.5,null]])check("clock_"+a+"_"+b,distance(a,b)===d);
 for(const start of [0,1,MOD-1,MOD-100,HALF])for(const d of [1,5,99,100,1000,HALF-1]){let end=(start+d)%MOD;check("wrap_roundtrip_"+start+"_"+d,distance(start,end)===d&&distance(end,start)===-d);}
 // Independent observation model: null removes prior value, omissions never refresh it.
 function model(){let epoch=0,valid=false,remote=null,local=null,fields=new Map;return {
  reset(){epoch++;valid=false;remote=null;local=null;fields.clear();return epoch},
  update(e,t,r,kind,patch){if(e!==epoch)return "foreign";if(!Number.isFinite(t)||!Number.isSafeInteger(r)||r<0||local!==null&&r<local)return "invalid";if(remote!==null&&t<remote)return "old";if(kind!=="full"&&kind!=="delta")return "invalid";if(kind==="delta"&&!valid)return "need_full";let next=kind==="full"?new Map:new Map(fields);for(const [k,v] of Object.entries(patch)){if(v===null)next.delete(k);else if(typeof v==="number"&&Number.isFinite(v))next.set(k,{value:v,received:r});else return "invalid";}fields=next;valid=true;remote=t;local=r;return "accepted"},
  read(k,t){let x=fields.get(k);return valid&&x&&Number.isSafeInteger(t)&&t>=local&&t-x.received<=10?{...x,sample_time_known:false}:null}
 }}
 let m=model(),e=m.reset();
 check("delta_without_base",m.update(e,1,1,"delta",{bed:0})==="need_full");
 check("full_zero",m.update(e,1,1,"full",{bed:0,nozzle:22})==="accepted"&&m.read("bed",1).value===0);
 check("query_age_not_sample_age",m.read("bed",1).sample_time_known===false);
 check("omission_retains_timestamp",m.update(e,2,7,"delta",{nozzle:23})==="accepted"&&m.read("bed",7).received===1);
 check("unchanged_expiry",m.read("bed",12)===null&&m.read("nozzle",12).value===23);
 check("explicit_null_removes",m.update(e,3,12,"delta",{nozzle:null})==="accepted"&&m.read("nozzle",12)===null);
 check("unknown_not_zero",m.read("bed",12)===null);
 check("remote_regression",m.update(e,2,13,"delta",{bed:24})==="old");
 check("local_regression",m.update(e,4,11,"delta",{bed:24})==="invalid");
 check("invalid_atomic",m.update(e,4,13,"delta",{bed:24,nozzle:"bad"})==="invalid"&&m.read("bed",13)===null);
 check("full_baseline_replacement",m.update(e,4,14,"full",{bed:24})==="accepted"&&m.read("nozzle",14)===null);
 let old=e;e=m.reset();check("prior_epoch",m.update(old,5,15,"full",{bed:25})==="foreign");check("restart_new_epoch",m.update(e,0,0,"full",{bed:25})==="accepted");
 // Only mathematical precondition checks, no controller or physical settings.
 function interpolation(points,x){if(!Array.isArray(points)||points.length<2||!Number.isFinite(x))return null;let sign=0;for(let i=0;i<points.length;i++){let [a,b]=points[i];if(!Number.isFinite(a)||!Number.isFinite(b))return null;if(i){let dx=a-points[i-1][0],dy=b-points[i-1][1];if(dx<=0||dy===0||sign&&Math.sign(dy)!==sign)return null;sign=Math.sign(dy);}}if(x<points[0][0]||x>points.at(-1)[0])return null;for(let i=1;i<points.length;i++)if(x<=points[i][0]){let [a,b]=points[i-1],[c,d]=points[i];return b+(d-b)*(x-a)/(c-a);}return null;}
 const p=[[0,10],[1,5],[2,0]];
 for(const [x,v] of [[0,10],[0.5,7.5],[1,5],[2,0],[-1,null],[3,null],[NaN,null]])check("interpolation_"+String(x),interpolation(p,x)===v);
 for(const [i,q] of [[[0,0],[0,1]],[[0,0],[1,0]],[[0,0],[1,1],[2,0]],[[1,1],[0,0]],[[0,0],[1,Infinity]],[[0,1]]].entries())check("invalid_table_"+i,interpolation(q,0)===null);
 const finitePositive=x=>Number.isFinite(x)&&x>0;
 for(const [i,[amplitude,period,ok]] of [[1,1,true],[0,1,false],[1,0,false],[-1,1,false],[1,-1,false],[NaN,1,false],[1,Infinity,false]].entries())check("estimation_precondition_"+i,(finitePositive(amplitude)&&finitePositive(period))===ok);
 return {schema:1,scope:"Independent synthetic clock, subscription observation and numeric precondition checks; no physical control, network stack, actual Klipper execution or safety validation.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases};
}
console.log(JSON.stringify(runTests(),null,2));
