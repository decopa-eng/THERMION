#!/usr/bin/env node
// Independent offline research model. No device or network access.
function runTests(){
 const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
 // Independent observation classification; no actuator control.
 function observe({configured,valid,value,observed,now}){if(configured!==true)return "unavailable";if(valid!==true||typeof value!=="number"||!Number.isFinite(value)||!Number.isSafeInteger(observed)||!Number.isSafeInteger(now)||now<observed)return "invalid";if(now-observed>10)return "stale";return value===0?"observed_zero":"observed_nonzero";}
 const normal={configured:true,valid:true,value:12,observed:0,now:0};
 for(const [name,patch,expect] of [["missing",{configured:false},"unavailable"],["no_status",{valid:false},"invalid"],["null",{value:null},"invalid"],["nan",{value:NaN},"invalid"],["infinite",{value:Infinity},"invalid"],["clock_back",{now:-1},"invalid"],["fractional_clock",{now:0.5},"invalid"],["zero",{value:0},"observed_zero"],["fresh",{now:10},"observed_nonzero"],["stale",{now:11},"stale"],["stale_zero",{value:0,now:11},"stale"],["negative_temperature",{value:-1},"observed_nonzero"]])check(name,observe({...normal,...patch})===expect);
 // Fan request and observation are separate evidence, not a safety decision.
 function fan(request,rpm){let status=observe(rpm);if(status!=="observed_zero"&&status!=="observed_nonzero")return status;if(rpm.value<0)return "invalid";if(!Number.isFinite(request)||request<0||request>1)return "invalid_request";if(request===0)return rpm.value===0?"zero_observed":"rotation_observed_without_request";return rpm.value===0?"request_without_observed_rotation":"rotation_observed_with_request";}
 for(const [name,req,patch,expect] of [["no_tach",1,{configured:false},"unavailable"],["tach_stale",1,{now:20},"stale"],["tach_zero",1,{value:0},"request_without_observed_rotation"],["tach_motion",1,{},"rotation_observed_with_request"],["coast",0,{},"rotation_observed_without_request"],["zero_off",0,{value:0},"zero_observed"],["negative_rpm",1,{value:-1},"invalid"],["invalid_request",2,{},"invalid_request"]])check(name,fan(req,{...normal,...patch})===expect);
 // Validate two-point mathematical preconditions only; no actual sensor coefficients.
 function pairOK(x1,y1,x2,y2){return [x1,y1,x2,y2].every(Number.isFinite)&&x1!==x2&&y1!==y2&&Number.isFinite((y2-y1)/(x2-x1))&&((y2-y1)/(x2-x1))!==0;}
 for(const [i,[a,b,c,d,expect]] of [[0,0,1,1,true],[0,1,1,0,true],[0,1,0,2,false],[0,1,1,1,false],[NaN,1,2,3,false],[0,1,1,Infinity,false],[0,0,Number.MIN_VALUE,1,false]].entries())check("calibration_"+i,pairOK(a,b,c,d)===expect);
 // Callback counter and elapsed clock represent different quantities.
 for(const [i,times] of [[0,1,2,3],[0,1,5,12],[0,4,8,12],[0,0,0,0]].entries()){let callbacks=times.length-1,elapsed=times.at(-1)-times[0];check("elapsed_vs_callback_"+i,callbacks===3&&elapsed===[3,12,12,0][i]);}
 return {schema:1,scope:"Independent synthetic observation and numerical validation checks; not production logic, no heater/fan actuation, no target execution. Clock units and input numbers synthetic.",total:cases.length,passed:cases.filter(c=>c.pass).length,cases};
}
console.log(JSON.stringify(runTests(),null,2));
