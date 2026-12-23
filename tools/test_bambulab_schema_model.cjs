#!/usr/bin/env node
// Independent synthetic read-only model. No network, hardware or production controller.
const fs=require("node:fs");
const path=require("node:path");
function runTests(e){
 const tests=[];const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 function check(name,pass){tests.push({name,pass:!!pass});if(!pass)throw Error(name);}
 const uint32=x=>Number.isInteger(x)&&x>=0&&x<=0xffffffff;
 const word=x=>Number.isInteger(x)&&x>=-2147483648&&x<=0xffffffff;
 const pair=x=>word(x)?[x>>>0&65535,x>>>16]:null;
 const fan=x=>uint32(x)?[x&255,x>>>8&255,x>>>16&255]:null;
 const hms=(attr,code)=>uint32(attr)&&uint32(code)?{module:attr>>>24,instance:attr>>>16&255,part:attr>>>8&255,reserved:attr&255,severity:["unknown","fatal","serious","common","info"][code>>>16]??"unknown",number:code&65535}:null;
 const names=["idle","slicing","prepare","starting","running","pause","pausing","resuming","finish","failed","finishing","stopping"];
 const state=x=>Number.isInteger(x)&&x>=0&&x<names.length?names[x]:"unknown";
 const legacy=x=>({IDLE:"idle",SLICING:"slicing",PREPARE:"prepare",RUNNING:"running",PAUSE:"pause",FINISH:"finish",FAILED:"failed"})[x]??"unknown";
 // Context only: preserve transition and disagreement, never returns a heat permit.
 const classify=(a,b)=>{let x=legacy(a),y=state(b);if(a===undefined)return y;if(b===undefined)return x;return x===y?x:"ambiguous";};
 for(const [x,expected] of [[0,[0,0]],[25,[25,0]],[0x00120034,[52,18]],[0x80010019|0,[25,32769]],[0xffffffff,[65535,65535]]])check("packed16_"+x,eq(pair(x),expected));
 for(const x of [null,"25",1.5,-2147483649,4294967296,NaN])check("packed_invalid_"+String(x),pair(x)===null);
 for(const [x,expected] of [[0,[0,0,0]],[0x00010203,[3,2,1]],[0xA1FF0080,[128,0,255]],[0xffffffff,[255,255,255]]])check("fan_bytes_"+x,eq(fan(x),expected));
 for(const x of [-1,1.5,"255",null,4294967296])check("fan_invalid_"+String(x),fan(x)===null);
 for(let i=0;i<names.length;i++)check("job_state_"+i,state(i)===names[i]);
 for(const x of [-1,12,"4",null,4.5])check("unknown_job_"+String(x),state(x)==="unknown");
 check("legacy_running",classify("RUNNING",undefined)==="running");
 check("numeric_only",classify(undefined,4)==="running");
 check("agreement",classify("RUNNING",4)==="running");
 check("disagreement",classify("RUNNING",5)==="ambiguous");
 check("finishing_distinct",classify(undefined,10)==="finishing");
 check("unknown_not_idle",classify("NEW_STATE",undefined)==="unknown");
 check("missing_not_idle",classify(undefined,undefined)==="unknown");
 for(let i=0;i<5;i++)check("hms_severity_"+i,hms(0x07020304,i*65536+0xabcd).severity===["unknown","fatal","serious","common","info"][i]);
 check("hms_subfields",eq(hms(0x07020304,0x00021234),{module:7,instance:2,part:3,reserved:4,severity:"serious",number:4660}));
 check("hms_future_severity",hms(0,0xffff0001).severity==="unknown");
 for(const x of [-1,null,"1",4294967296])check("hms_invalid_"+String(x),hms(x,0)===null&&hms(0,x)===null);
 check("model_count",e.models.length===18&&new Set(e.models.map(x=>x.id)).size===18);
 const m=id=>e.models.find(x=>x.id===id);
 check("x1c_monitor_not_edit",m("BL-P001").display_inferred===true&&m("BL-P001").flags.edit===false);
 check("p1s_explicit_display_false",m("C12").flags.chamber===true&&m("C12").display_inferred===false);
 check("p1p_fan_not_chamber",m("C11").flags.chamber===false&&m("C11").flags.chamber_fan===true);
 check("x1e_edit",m("C13").flags.edit===true);
 check("unknown_model_flags_not_false",m("N8").display_inferred===null&&m("N8").flags.edit===null);
 return {schema:1,scope:"Synthetic bit-pattern decoding and context classification only. No commands, hardware, safe temperature validation, actual parser conformance or physical limits.",total:tests.length,passed:tests.filter(x=>x.pass).length,cases:tests};
}
const e=JSON.parse(fs.readFileSync(path.join(__dirname,"../research/bambulab-02-evidence.json"),"utf8"));
console.log(JSON.stringify(runTests(e),null,2));
