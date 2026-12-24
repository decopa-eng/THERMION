// Independent dimensionless resource-lifetime model; no device constants.
"use strict";
function run() {
  let cases=0, overlapWins=0, serialWins=0, both=0, neither=0;
  let peakStrict=0, latencyStrict=0, assertions=0;
  for(let b=0;b<=3;b++) for(let o=1;o<=4;o++) for(let n=1;n<=4;n++)
  for(let d=0;d<=4;d++) for(let h=1;h<=4;h++)
  for(let cap=1;cap<=12;cap++) for(let deadline=1;deadline<=8;deadline++) {
    const peak=(start)=>{
      let p=b;
      for(let t=0;t<=d+h;t++){
        const old=t<d?o:0;
        // New operation remains resident through completion.
        const next=t>=start&&t<=start+h?n:0;
        p=Math.max(p,b+old+next);
      }
      return p;
    };
    const a=peak(0), s=peak(d), af=h, sf=d+h;
    if(a!==b+(d>0?o+n:n) || s!==b+Math.max(d>0?o:0,n)) throw Error("peak mismatch");
    if(a<s || af>sf) throw Error("dominance mismatch");
    assertions+=2; cases++;
    peakStrict+=a>s?1:0; latencyStrict+=af<sf?1:0;
    const x=a<=cap&&af<=deadline,y=s<=cap&&sf<=deadline;
    if(x&&y)both++;else if(x)overlapWins++;else if(y)serialWins++;else neither++;
  }
  if(both+overlapWins+serialWins+neither!==cases)throw Error("partition");
  return {cases,assertions:assertions+1,peakStrict,latencyStrict,both,overlapOnly:overlapWins,serialOnly:serialWins,neither};
}
console.log(JSON.stringify(run()));
