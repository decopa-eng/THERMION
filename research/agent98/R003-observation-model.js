"use strict";
// Original dimensionless research model; no hardware access or reference implementation.
function run(){
  // Dimensionless three-node heat balance. All constants are invented research fixtures.
  const witnesses=[];
  for(const coupling of [0.25,0.5,1,2,4]){
    const h=2,a=1,s=1+1/coupling;
    const p=3,q=1+s,gh=1,ha=1,ga=2,gs=1,sa=coupling;
    const rh=p-gh*h-ha*(h-a),ra=ha*(h-a)+sa*(s-a)-ga*a,rs=q-gs*s-sa*(s-a);
    if(Math.max(Math.abs(rh),Math.abs(ra),Math.abs(rs))>1e-12)throw Error("equilibrium");
    witnesses.push({coupling,h,a,s,heaterInput:p,independentSource:q,residual:[rh,ra,rs]});
  }
  function trajectory(p,dt){
    let x=[...p.initial], ledger=0, maxResidual=0, rises=0, peak=[...x];
    const energy=x=>p.cap[0]*x[0]+p.cap[1]*x[1]+p.cap[2]*x[2];
    const initialE=energy(x);
    const steps=Math.round(24/dt);
    // Forward Euler with positive coefficients and exact per-step energy balance.
    for(let i=0;i<steps;i++){
      const [h,a,s]=x;
      const ha=p.ha*(h-a),sa=p.sa*(s-a);
      const source=p.q,loss=p.gh*h+p.ga*a+p.gs*s;
      const dx=[(-p.gh*h-ha)/p.cap[0],(ha+sa-p.ga*a)/p.cap[1],(source-p.gs*s-sa)/p.cap[2]];
      const y=x.map((v,k)=>v+dt*dx[k]);
      if(y.some(v=>!Number.isFinite(v)||v< -1e-10))throw Error("nonnegative invariant");
      if(y[1]>a+1e-12)rises++;
      for(let k=0;k<3;k++)peak[k]=Math.max(peak[k],y[k]);
      ledger+=dt*(source-loss);
      maxResidual=Math.max(maxResidual,Math.abs(energy(y)-initialE-ledger));
      x=y;
    }
    return {end:x,peak,rises,maxResidual,steps};
  }
  let cases=0, steps=0,maxEnergyResidual=0,maxEndpointDelta=0,maxPeakDelta=0,riseCases=0,initialRise=0,hiddenPeakAboveBoth=0;
  const representative=[];
  // 3^5 cases: no heater input; independent source, mixing, ambient loss, stored heat, mass.
  for(const q of [0,1,3])for(const sa of [0.25,1,4])for(const ga of [0.5,1,2])for(const stored of [0,1,3])for(const mass of [1,2,4]){
    const p={q,sa,ga,initial:[stored,0.5,stored],cap:[1,2,mass],ha:1,gh:0.5,gs:0.5};
    const coarse=trajectory(p,1/64), fine=trajectory(p,1/128);
    cases++;steps+=coarse.steps+fine.steps;
    maxEnergyResidual=Math.max(maxEnergyResidual,coarse.maxResidual,fine.maxResidual);
    maxEndpointDelta=Math.max(maxEndpointDelta,...coarse.end.map((v,k)=>Math.abs(v-fine.end[k])));
    maxPeakDelta=Math.max(maxPeakDelta,...coarse.peak.map((v,k)=>Math.abs(v-fine.peak[k])));
    if(fine.rises>0)riseCases++;
    if(p.ha*(stored-0.5)+sa*(stored-0.5)-ga*0.5>0)initialRise++;
    if(fine.peak[2]>Math.max(fine.peak[0],fine.peak[1])+1e-8)hiddenPeakAboveBoth++;
    if(q===3&&sa===0.25&&ga===1&&stored===0&&mass===2)representative.push({p,coarse,fine});
  }
  if(cases!==243||maxEnergyResidual>1e-8||maxEndpointDelta>0.02||maxPeakDelta>0.03)throw Error("numeric research checks");
  const widths=[],samples=16;let phaseCases=0,missed=0;
  for(let width=1;width<=8;width++){
    let hits=0;
    for(let phase=0;phase<samples;phase++){
      // Exact discrete periodic event; one point sampled per period.
      const event=Array.from({length:samples},(_,t)=>((t-phase+samples)%samples)<width);
      const captured=event[0];
      const oracle=phase===0||phase>samples-width;
      if(captured!==oracle)throw Error("phase oracle");
      if(captured)hits++;else missed++;
      phaseCases++;
    }
    if(hits!==width)throw Error("coverage");
    widths.push({width,phases:samples,hits,misses:samples-hits});
  }
  // Same event history, different sample phase; sampled peak vs event-aware counter.
  const synthetic=[0,0,1,0,0,0,0,0,1,0,0,0,0,0,1,0];
  const sampled=synthetic.filter((_,i)=>i%4===0);
  const observedEvents=synthetic.reduce((a,v)=>a+v,0);
  return {equilibrium:{witnesses},transient:{cases,steps,maxEnergyResidual,maxEndpointDelta,maxPeakDelta,riseCases,initialRise,hiddenPeakAboveBoth,representative},sampling:{phaseCases,missed,widths,historyExample:{samples:synthetic.length,sampled,pointSampleSum:sampled.reduce((a,v)=>a+v,0),actualEventSlots:observedEvents}}};
}
console.log(JSON.stringify(run(),null,2));
