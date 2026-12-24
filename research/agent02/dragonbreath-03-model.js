// THERMION Ajan 02 R003. Original synthetic research; no device access, no imports.
function run(){
  // Research-only logical counterexample enumeration, not firmware or a controller.
  const labels=["bootReady","identityKnown","sensorValid","sensorFresh","sensorSafe","actuatorConsistent","faultFree","intentPresent","authorityCurrent","epochMatches","coherentSnapshot","explicitOffAbsent"];
  let rows=0, admissible=0;const witness={};
  for(let bits=0;bits<2**labels.length;bits++){
    const x=Object.fromEntries(labels.map((l,i)=>[l,Boolean(bits&(1<<i))]));
    const expected=labels.every(l=>x[l]);
    rows++;admissible+=Number(expected);
    for(const omitted of labels){
      const weakened=labels.filter(l=>l!==omitted).every(l=>x[l]);
      if(weakened&&!expected&&!witness[omitted]) witness[omitted]=bits;
    }
  }
  if(rows!==4096||admissible!==1||Object.keys(witness).length!==labels.length)throw Error("truth table mismatch");
  // Closed-form synthetic two-node conduction at zero external input.
  // q = k*(hot-cold); dCold = q - loss*(cold-ambient).
  // Dimensionless values: illustrative counterexamples, not physical calibration.
  let combinations=0,positive=0,nonpositive=0;let first=null;
  for(const hot of [1,2,3,4])for(const cold of [0,1,2,3])for(const ambient of [0,1])for(const k of [0.1,0.3,0.6])for(const loss of [0.1,0.3,0.6]){
    if(hot<cold||cold<ambient)continue;
    const slope=k*(hot-cold)-loss*(cold-ambient);
    combinations++;
    if(slope>1e-12){positive++;if(!first)first={hot,cold,ambient,k,loss,slope};}else nonpositive++;
  }
  if(!positive||!nonpositive||positive+nonpositive!==combinations)throw Error("thermal enumeration mismatch");
  // A shared measurement bias can preserve agreement yet underestimate both real temperatures.
  let pairs=0,hidden=0;for(const actual of [1,2,3,4])for(const bias of [-2,-1,0,1,2]){
    pairs++;const a=actual+bias,b=actual+bias;if(a===b&&a<actual)hidden++;
  }
  if(pairs!==20||hidden!==8)throw Error("common mode mismatch");
  return {schema:1,scope:"synthetic research only; no hardware or target execution",authority:{rows,admissible,omission_counterexamples:witness},residual_energy:{combinations,positive,nonpositive,first},common_mode:{pairs,hidden},checks:3,result:"PASS"};
}
console.log(JSON.stringify(run(),null,2));
