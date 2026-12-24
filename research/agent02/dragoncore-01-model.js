// Independent R007 illustrative abstract properties; not an implementation or conformance test.
function run(){
 const facts=["authorized","fresh","coherent","epochMatches","localSafe","intent"];
 let cases=0,allowed=0,advisoryChanges=0,violations=0;
 for(let bits=0;bits<64;bits++){
   const state=facts.map((_,i)=>Boolean(bits&(1<<i)));
   const policy=state.every(Boolean);
   for(const advisory of [false,true]){
     cases++;allowed+=Number(policy);
     const candidate=policy;
     if(candidate!==policy)advisoryChanges++;
     if(advisory&&!state[0]&&candidate)violations++;
   }
 }
 if(cases!==128||allowed!==2||advisoryChanges||violations)throw Error("authority model");
 let histories=0,complete=0,invalidated=0;const witness=[];
 for(let cap=1;cap<=5;cap++)for(let initial=0;initial<=cap;initial++)for(let reads=0;reads<=initial;reads++)for(let writes=0;writes<=7;writes++){
   const before=Array.from({length:initial},(_,i)=>i);
   const retained=[...before,...Array.from({length:writes},(_,i)=>initial+i)].slice(-cap);
   const remaining=before.slice(reads);
   const intact=remaining.every(x=>retained.includes(x));
   histories++;if(intact)complete++;else{invalidated++;if(witness.length<3)witness.push({cap,initial,reads,writes});}
 }
 if(histories!==440||complete+invalidated!==histories||!invalidated)throw Error("history model");
 const modes=["unknown","idle","heating","fault"];
 const intents=["none","stop","start","clear"];
 let uiCases=0,stopCases=0,ambiguousStop=0;
 for(const before of modes)for(const after of modes)for(const intent of intents){
   uiCases++;
   if(intent==="stop"){stopCases++;const emitted="stop";if(emitted!=="stop")throw Error("stop identity");if(before==="heating"&&after!=="heating")ambiguousStop++;}
 }
 if(uiCases!==64||stopCases!==16||ambiguousStop!==3)throw Error("UI count");
 return {result:"PASS",checks:3,authority:{cases,allowed,advisoryChanges,violations},history:{histories,complete,invalidated,witness},ui:{uiCases,stopCases,ambiguousStop},total:cases+histories+uiCases,scope:"synthetic logical demonstrations, no firmware, network, hardware or production implementation test"};
}
console.log(JSON.stringify(run(),null,2));
