// Independent R013 evidence classification; no device access or SDK calls.
function run(){
  // Abstract independent storage outcomes; not a model of NVS internals.
  const fields=["old","new","missing","corrupt"];
  const rows=[];let bothOld=0,bothNew=0,mixed=0,invalid=0;
  for(const left of fields)for(const right of fields){
    const complete=[left,right].every(x=>x==="old"||x==="new");
    const coherent=complete&&left===right;
    if(coherent&&left==="old")bothOld++;
    else if(coherent)bothNew++;
    else if(complete)mixed++;
    else invalid++;
    rows.push({left,right,complete,coherent});
  }
  if(bothOld!==1||bothNew!==1||mixed!==2||invalid!==12)throw Error("classification");
  // Abstract observed evidence: transfer, validation, boot selection, boot identity,
  // self-test and confirmation. No actual OTA calls, no product state machine.
  let combinations=0,complete=0,progressOnlyFalsePositive=0,validationOnlyFalsePositive=0;
  for(let bits=0;bits<64;bits++){
    const flags=Array.from({length:6},(_,i)=>Boolean(bits&(1<<i)));
    const all=flags.every(Boolean);
    combinations++;
    if(all)complete++;
    if(flags[0]&&!all)progressOnlyFalsePositive++;
    if(flags[0]&&flags[1]&&!all)validationOnlyFalsePositive++;
  }
  if(combinations!==64||complete!==1||progressOnlyFalsePositive!==31||validationOnlyFalsePositive!==15)throw Error("evidence classification");
  return {result:"PASS",checks:2,storage:{cases:rows.length,bothOld,bothNew,mixed,invalid,rows},ota:{combinations,complete,progressOnlyFalsePositive,validationOnlyFalsePositive},scope:"symbolic classifications only; not probabilities, real power loss, NVS transactions, OTA protocol, safety or firmware tests"};
}
console.log(JSON.stringify(run(),null,2));
