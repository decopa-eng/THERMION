// THERMION R005: independent synthetic evidence audit; no hardware or SDK calls.
function run(){
  const map=[[0,12],[1,13],[2,5],[3,6],[4,18],[5,19],[6,20],[7,21],[8,22],[9,23],[10,16],[18,26],[19,27],[20,30],[21,31]];
  const ground=[1,2,11,14,...Array.from({length:18},(_,i)=>36+i)];
  const nc=[4,7,9,10,15,17,24,25,28,29,32,33,34,35];
  const all=[...map.map(x=>x[1]),...ground,...nc,3,8];
  const assert=(x,msg)=>{if(!x)throw Error(msg)};
  assert(all.length===53&&new Set(all).size===53&&all.every(x=>x>=1&&x<=53),"pad partition");
  assert(map.length===15&&new Set(map.map(x=>x[0])).size===15,"GPIO mapping");
  let crossNamespace=0;for(const [g,p] of map)if(g!==p)crossNamespace++;
  assert(crossNamespace===15,"namespace mismatch count");
  const ev=["ok0","ok1","fail0","fail1","heartbeat","tick","reset","remap"];
  let paths=0,heartbeatWitnesses=0,staleWitnesses=0,epochWitnesses=0,first={};
  for(const a of ev)for(const b of ev)for(const c of ev)for(const d of ev){
    const seq=[a,b,c,d];let now=0,loop=null,epoch=0,s=[null,null];
    for(const e of seq){
      now++;
      if(e==="reset"||e==="remap"){epoch++;loop=null;}
      else if(e==="heartbeat"){loop=now;}
      else if(e.startsWith("ok")){s[Number(e[2])]={time:now,epoch,ok:true};loop=now;}
      else if(e.startsWith("fail")){s[Number(e[4])]={time:now,epoch,ok:false};loop=now;}
    }
    const recent=x=>x!==null&&now-x<=2; // synthetic ticks, not product limit
    const valid=s.every(x=>x&&x.ok&&recent(x.time)&&x.epoch===epoch);
    const heartbeat=recent(loop);
    const priorEpoch=s.some(x=>x&&x.ok&&x.epoch!==epoch);
    const stale=s.some(x=>x&&x.ok&&!recent(x.time));
    paths++;
    if(heartbeat&&!valid){heartbeatWitnesses++;first.heartbeat??=seq;}
    if(heartbeat&&!valid&&stale){staleWitnesses++;first.stale??=seq;}
    if(heartbeat&&!valid&&priorEpoch){epochWitnesses++;first.epoch??=seq;}
  }
  assert(paths===4096&&heartbeatWitnesses>0&&staleWitnesses>0&&epochWitnesses>0,"history counterexamples");
  let validPoints=0,invalidPoints=0;const sensitivity=[];
  for(const v of [0,0.01,0.1,0.5,0.9,0.99,1]){
    if(v<=0||v>=1){invalidPoints++;continue;}
    validPoints++;sensitivity.push({normalizedVoltage:v,relativeSensitivity:Number((1/(v*(1-v))).toFixed(6))});
  }
  assert(validPoints===5&&invalidPoints===2&&sensitivity[0].relativeSensitivity>sensitivity[2].relativeSensitivity,"divider sensitivity");
  return {schema:1,result:"PASS",checks:5,module:{gpioCount:15,totalPads:53,ground:ground.length,nc:nc.length,power:1,enable:1,gpioPadPairs:map,crossNamespace},history:{paths,heartbeatWitnesses,staleWitnesses,epochWitnesses,first,syntheticAgeLimitTicks:2},divider:{validPoints,invalidPoints,sensitivity},scope:"offline evidence audit, no production thresholds or device access"};
}
console.log(JSON.stringify(run(),null,2));
