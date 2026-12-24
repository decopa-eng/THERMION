"use strict";
// Original abstract clock-domain counterexample model, no real clocks or device.
function model(){
  const policies=["wall_delta","receipt_age","ignore_epoch","clamp_negative_wall"];
  const results=Object.fromEntries(policies.map(k=>[k,{falseAccept:0,falseReject:0,firstFalseAccept:null,firstFalseReject:null}]));
  let total=0,eligible=0;const ttl=3;
  for(const sameEpoch of [false,true])for(let delivery=0;delivery<=8;delivery++)for(let residence=0;residence<=8;residence++)for(let wallStep=-12;wallStep<=12;wallStep++){
    const trueAge=delivery+residence;
    const wallAge=trueAge+wallStep;
    const expected=sameEpoch&&trueAge<=ttl;
    // All clocks are abstract integer units. Capture is locally attributable
    // only in the same epoch; no cross-device timestamp subtraction allowed.
    const decisions={wall_delta:sameEpoch&&wallAge>=0&&wallAge<=ttl,
      receipt_age:sameEpoch&&residence<=ttl,ignore_epoch:trueAge<=ttl,
      clamp_negative_wall:sameEpoch&&Math.max(0,wallAge)<=ttl};
    total++;eligible+=Number(expected);
    for(const k of policies){const r=results[k],x={sameEpoch,delivery,residence,wallStep,trueAge,wallAge,expected,actual:decisions[k]};
      if(decisions[k]&&!expected){r.falseAccept++;r.firstFalseAccept??=x}
      if(!decisions[k]&&expected){r.falseReject++;r.firstFalseReject??=x}
    }
  }
  if(total!==4050||eligible!==250||policies.some(k=>!results[k].falseAccept))throw Error("coverage invariant");
  return {ttl,total,eligible,results};
}
console.log(JSON.stringify(model(),null,2));
