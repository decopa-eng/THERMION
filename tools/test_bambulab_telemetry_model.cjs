#!/usr/bin/env node
// Synthetic read-only telemetry research model. Not production code.
function runTests(){
 const object=x=>x!==null&&typeof x==="object"&&!Array.isArray(x);
 const own=(x,k)=>Object.prototype.hasOwnProperty.call(x,k);
 const numeric=x=>typeof x==="number"&&Number.isFinite(x);
 const packed=x=>Number.isInteger(x)&&x>=-2147483648&&x<=4294967295;
 const ageLimit=10; // synthetic clock units only
 function model(){
  let epoch=0,connected=false,base=false,clock=0,fields={};
  function clear(){base=false;fields={};}
  function put(dst,key,value,t){dst[key]={value,observed_at:t};}
  return {
   connect(){epoch++;connected=true;clock=0;clear();return epoch},
   disconnect(){connected=false;clear()},
   feed(e,p,t){
    if(!connected||e!==epoch)return "stale_epoch";
    if(!Number.isSafeInteger(t)||t<clock)return "invalid_clock";
    clock=t;
    function invalid(){clear();return "invalid";}
    if(!object(p)||!object(p.print))return invalid();
    const q=p.print;
    if(q.command!=="push_status")return "ignored";
    const kind=own(q,"msg")?q.msg:0;
    if(kind!==0&&kind!==1)return invalid();
    if(kind===1&&!base)return "need_full";
    const next=kind===0?{}:{...fields};
    for(const [key,dst] of [["chamber_temper","chamber"],["ctt","target"]]){
     if(own(q,key)){if(!numeric(q[key]))return invalid();put(next,dst,q[key],t);}
    }
    if(own(q,"device")&&!object(q.device))return invalid();
    if(object(q.device)&&own(q.device,"ctc")&&!object(q.device.ctc))return invalid();
    const c=q.device?.ctc;
    if(object(c)&&own(c,"info")&&!object(c.info))return invalid();
    if(object(c?.info)&&own(c.info,"temp")){
     const x=c.info.temp;if(!packed(x))return invalid();
     const bits=x>>>0,measured=bits&65535,target=bits>>>16;
     // Conservative independent policy: conflicting same-frame representations invalidate baseline.
     if((own(q,"chamber_temper")&&q.chamber_temper!==measured)||(own(q,"ctt")&&q.ctt!==target))return invalid();
     put(next,"chamber",measured,t);put(next,"target",target,t);
    }
    if(own(q,"gcode_state")){if(typeof q.gcode_state!=="string"||!q.gcode_state.length)return invalid();put(next,"state",q.gcode_state,t);}
    for(const key of ["mc_percent","mc_remaining_time"]){
     if(own(q,key)){
      const v=q[key];const n=typeof v==="string"&&/^[0-9]+$/.test(v)?Number(v):v;
      if(!Number.isSafeInteger(n)||n<0||(key==="mc_percent"&&n>100))return invalid();
      put(next,key,n,t);
     }
    }
    if(own(q,"print_error")){if(!Number.isSafeInteger(q.print_error)||q.print_error<0)return invalid();put(next,"print_error",q.print_error,t);}
    if(own(q,"hms")){if(!Array.isArray(q.hms))return invalid();put(next,"hms_count",q.hms.length,t);}
    fields=next;base=true;return "accepted";
   },
   get(key,t){const v=fields[key];return connected&&base&&v&&Number.isSafeInteger(t)&&t>=clock&&t>=v.observed_at&&t-v.observed_at<=ageLimit?{...v}:null;},
   baseline(){return base;}
  };
 }
 const full=q=>({print:{command:"push_status",msg:0,...q}}),diff=q=>({print:{command:"push_status",msg:1,...q}});
 const results=[];function check(name,pass){results.push({name,pass:!!pass});if(!pass)throw Error(name);}
 let m=model(),e=m.connect();
 check("diff_before_full",m.feed(e,diff({gcode_state:"IDLE"}),0)==="need_full"&&!m.baseline());
 check("legacy_full",m.feed(e,full({chamber_temper:24.5,ctt:0,gcode_state:"IDLE",mc_percent:"0",mc_remaining_time:0,print_error:0,hms:[]}),1)==="accepted"&&m.get("chamber",1).value===24.5&&m.get("target",1).value===0);
 check("zero_distinct_from_missing",m.get("target",1).value===0&&m.get("unseen",1)===null);
 check("integer_string_progress",m.get("mc_percent",1).value===0);
 check("diff_keeps_original_timestamp",m.feed(e,diff({mc_percent:12}),7)==="accepted"&&m.get("chamber",7).observed_at===1&&m.get("mc_percent",7).value===12);
 check("per_field_expiry",m.get("chamber",12)===null&&m.get("mc_percent",12).value===12);
 check("same_value_refreshes_only_present_field",m.feed(e,diff({chamber_temper:24.5}),12)==="accepted"&&m.get("chamber",12).observed_at===12&&m.get("state",12)===null);
 check("full_replaces_missing_fields",m.feed(e,full({gcode_state:"IDLE"}),13)==="accepted"&&m.get("chamber",13)===null);
 check("packed_low_high",m.feed(e,full({device:{ctc:{info:{temp:23}}}}),14)==="accepted"&&m.get("chamber",14).value===23&&m.get("target",14).value===0);
 check("packed_equal_dual_representation",m.feed(e,full({chamber_temper:25,ctt:0,device:{ctc:{info:{temp:25}}}}),15)==="accepted");
 check("packed_bit_split_sentinel",m.feed(e,full({device:{ctc:{info:{temp:0x80010019|0}}}}),16)==="accepted"&&m.get("chamber",16).value===25&&m.get("target",16).value===32769);
 check("packed_conflict_rejected",m.feed(e,full({chamber_temper:26,device:{ctc:{info:{temp:25}}}}),17)==="invalid"&&!m.baseline()&&m.get("chamber",17)===null);
 check("no_diff_after_error",m.feed(e,diff({chamber_temper:25}),18)==="need_full");
 check("full_without_msg",m.feed(e,{print:{command:"push_status",chamber_temper:25}},19)==="accepted"&&m.get("chamber",19).value===25);
 check("unrelated_command_no_refresh",m.feed(e,{print:{command:"unrelated",chamber_temper:29}},20)==="ignored"&&m.get("chamber",20).value===25&&m.get("chamber",20).observed_at===19);
 check("clock_regression_rejected",m.feed(e,diff({chamber_temper:26}),18)==="invalid_clock"&&m.get("chamber",20).value===25);
 check("disconnect_invalidates", (m.disconnect(),m.get("chamber",20)===null&&!m.baseline()));
 const old=e;e=m.connect();
 check("late_old_epoch_ignored",m.feed(old,full({chamber_temper:30}),1)==="stale_epoch"&&!m.baseline());
 check("reconnect_requires_full",m.feed(e,diff({chamber_temper:24}),1)==="need_full");
 check("new_epoch_full",m.feed(e,full({chamber_temper:24}),2)==="accepted"&&m.get("chamber",2).value===24);
 const bad=[["null_temperature",{chamber_temper:null}],["string_temperature",{chamber_temper:"24"}],["nan_temperature",{chamber_temper:NaN}],["packed_fraction",{device:{ctc:{info:{temp:1.5}}}}],["packed_out_of_range",{device:{ctc:{info:{temp:4294967296}}}}],["bad_nested_shape",{device:{ctc:null}}],["progress_out_of_range",{mc_percent:101}],["progress_noncanonical",{mc_percent:"12x"}],["negative_remaining",{mc_remaining_time:-1}],["hms_nonarray",{hms:{}}],["error_noninteger",{print_error:1.5}],["state_nonstring",{gcode_state:1}],["unsupported_message_type",{msg:2}]];
 for(const [name,v] of bad){m=model();e=m.connect();m.feed(e,full({chamber_temper:24}),0);check(name,m.feed(e,diff(v),1)==="invalid"&&!m.baseline()&&m.get("chamber",1)===null);}
 m=model();e=m.connect();m.feed(e,full({hms:[{}],print_error:1}),0);check("hms_empty_is_observed",m.feed(e,diff({hms:[],print_error:0}),1)==="accepted"&&m.get("hms_count",1).value===0&&m.get("print_error",1).value===0);
 check("unknown_fields_not_published",m.feed(e,diff({new_extension:123}),2)==="accepted"&&m.get("new_extension",2)===null);
 return {schema:1,scope:"Independent read-only telemetry policy model; synthetic clock and bit-pattern sentinels, not physical temperature limits, production parser or printer commands. No network/device execution.",synthetic_age_limit:ageLimit,passed:results.filter(r=>r.pass).length,total:results.length,cases:results};
}
console.log(JSON.stringify(runTests(),null,2));
