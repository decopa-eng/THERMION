"use strict";
// Original finite measurement-accounting witnesses. Snapshots after t slots and before switch at t; current run is not committed. No SDK calls or device operations.
function study(){
 const wraps=[];
 for(const modulus of [8,16,32]){
  const row={modulus,pairs:0,guardMismatch:0,modularMismatch:0,shortGuardMismatch:0,shortModularMismatch:0,longPairs:0};
  for(let start=0;start<modulus;start++)for(let d=1;d<2*modulus;d++){
   const end=(start+d)%modulus,guard=end>start?end-start:0,mod=(end-start+modulus)%modulus;
   row.pairs++;row.guardMismatch+=guard!==d;row.modularMismatch+=mod!==d;
   if(d<modulus){row.shortGuardMismatch+=guard!==d;row.shortModularMismatch+=mod!==d}else row.longPairs++;
  }
  if(row.shortGuardMismatch!==modulus*(modulus-1)/2||row.shortModularMismatch!==0||row.modularMismatch!==modulus*modulus||row.guardMismatch!==row.shortGuardMismatch+row.longPairs)throw Error("counter count");
  wraps.push(row);
 }
 const snapshots={schedules:0,windows:0,exactBoth:0,mismatchEither:0,sumUnder:0,sumEqual:0,sumOver:0,maxAbsTaskError:0,maxAbsSumError:0};
 for(let mask=0;mask<256;mask++){
  const exact=[[0,0]],reported=[[0,0]];let last=-1,pending=0,committed=[0,0],elapsed=[0,0];
  for(let i=0;i<8;i++){
   const id=(mask>>i)&1;if(last!==id&&last!==-1){committed[last]+=pending;pending=0}
   last=id;pending++;elapsed[id]++;
   exact.push(elapsed.slice());reported.push(committed.slice());
   if(committed[0]+committed[1]+pending!==i+1)throw Error("conservation");
  }
  for(let a=0;a<8;a++)for(let b=a+1;b<=8;b++){
   const err=[0,1].map(k=>(reported[b][k]-reported[a][k])-(exact[b][k]-exact[a][k]));
   const sum=err[0]+err[1];snapshots.windows++;snapshots.exactBoth+=err.every(x=>x===0);snapshots.mismatchEither+=err.some(x=>x!==0);
   snapshots.sumUnder+=sum<0;snapshots.sumEqual+=sum===0;snapshots.sumOver+=sum>0;
   snapshots.maxAbsTaskError=Math.max(snapshots.maxAbsTaskError,...err.map(Math.abs));snapshots.maxAbsSumError=Math.max(snapshots.maxAbsSumError,Math.abs(sum));
  }
  snapshots.schedules++;
 }
 if(snapshots.windows!==9216||snapshots.exactBoth+snapshots.mismatchEither!==snapshots.windows||snapshots.sumUnder+snapshots.sumEqual+snapshots.sumOver!==snapshots.windows)throw Error("partition");
 const frequency=[];for(const a of [80,160])for(const b of [80,160])for(let x=1;x<=8;x++)for(let y=1;y<=8;y++){const time=x/(x+y),cycles=a*x/(a*x+b*y);frequency.push({a,b,x,y,absError:Math.abs(cycles-time),different:a!==b})}
 const maxShareError=Math.max(...frequency.map(r=>r.absError));
 return {wraps,snapshots,frequency:{cases:frequency.length,different:frequency.filter(r=>r.different).length,maxShareError},realU32WrapSeconds:{espTimer1MHz:2**32/1e6,cpu80MHz:2**32/80e6,cpu160MHz:2**32/160e6}};
}
console.log(JSON.stringify(study(),null,2));
