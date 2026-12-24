"use strict";
// Original dimensionless research, not sensor calibration or firmware.
function study(){
 const f=x=>x/(64-x), grid=Array.from({length:25},(_,i)=>8+2*i), shifts=[-4,-2,0,2,4], noise=[-1,0,1];
 const r={pairs:0,commonCases:0,unequalCommonDiffChanged:0,unequalCommonOrderChanged:0,equalCommonNonzeroBias:0,sharedIntervalStrictlyNarrower:0,sharedIntervalEqual:0,independentNoiseCases:0,noiseOrderOrTieChanged:0,maxSharedWidth:0,maxIndependentWidth:0};
 for(const a of grid)for(const b of grid){
  r.pairs++;const exact=f(a)-f(b),shared=[],independent=[];
  for(const s of shifts){r.commonCases++;const x=f(a+s)-f(b+s);if(a!==b&&Math.abs(x-exact)>1e-12)r.unequalCommonDiffChanged++;if(Math.sign(a-b)!==Math.sign(x))r.unequalCommonOrderChanged++;if(a===b&&s!==0&&f(a+s)!==f(a))r.equalCommonNonzeroBias++;
    for(const t of shifts)independent.push(f(a+s)-f(b+t));
    for(const i of noise)for(const j of noise){const y=f(a+s+i)-f(b+s+j);r.independentNoiseCases++;if(Math.sign(a-b)!==Math.sign(y))r.noiseOrderOrTieChanged++;}
    shared.push(x);
  }
  const lo=Math.min(...shared),hi=Math.max(...shared),l=Math.min(...independent),h=Math.max(...independent);
  if(lo<l-1e-12||hi>h+1e-12)throw Error("shared subset");
  if(h-l>hi-lo+1e-12)r.sharedIntervalStrictlyNarrower++;else r.sharedIntervalEqual++;
  r.maxSharedWidth=Math.max(r.maxSharedWidth,hi-lo);r.maxIndependentWidth=Math.max(r.maxIndependentWidth,h-l);
 }
 const g=[8,16,24,32,40,48,56],m={tuples:0,equal:0,strict:0,maxGap:0,witness:null};
 for(let i=0;i<7**5;i++){let n=i,seq=[];for(let k=0;k<5;k++){seq.push(g[n%7]);n=Math.floor(n/7)}
  const a=seq.reduce((s,x)=>s+f(x),0)/5,b=f(seq.reduce((s,x)=>s+x,0)/5),gap=a-b;m.tuples++;
  const constant=seq.every(x=>x===seq[0]);if(constant){if(Math.abs(gap)>1e-12)throw Error("constant");m.equal++;}else{if(!(gap>1e-12))throw Error("strict convexity");m.strict++}
  if(gap>m.maxGap){m.maxGap=gap;m.witness={seq,averageConverted:a,convertedAverage:b}}
 }
 if(r.pairs!==625||r.commonCases!==3125||r.unequalCommonOrderChanged!==0||r.equalCommonNonzeroBias!==100||r.sharedIntervalStrictlyNarrower+r.sharedIntervalEqual!==625||r.independentNoiseCases!==28125||m.equal!==7||m.strict!==16800)throw Error("counts");
 return {r,m,assumptions:"Dimensionless invented grid, additive uncertainty only; common shift not an actual reference circuit; f strictly increasing/convex in this domain. Widths are finite-grid envelopes, not continuous uncertainty intervals, physical temperature, calibration or safety thresholds."}
}
console.log(JSON.stringify(study(),null,2));
