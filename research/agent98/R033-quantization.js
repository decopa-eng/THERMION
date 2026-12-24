"use strict";
// Original dimensionless sequence quantization model, not a control algorithm.
function study(){
 const policies=["each_trunc","each_nearest_even","end_trunc","end_nearest_even"];
 const a=Object.fromEntries(policies.map(p=>[p,{histories:0,exact:0,nonzero:0,positiveError:0,negativeError:0,maxAbsNumeratorError:0,sumNumeratorError:0,witness:null}]));
 const roundEven=(n,d)=>{const s=n<0?-1:1,m=Math.abs(n),q=Math.floor(m/d),r=m%d;return s*(q+Number(2*r>d||2*r===d&&q%2===1))};
 for(const d of [2,3,4,5,8])for(let h=0;h<5**6;h++){
   let v=h;const x=Array.from({length:6},()=>{const t=v%5-2;v=Math.floor(v/5);return t});
   const sum=x.reduce((u,w)=>u+w,0);
   const results=[x.reduce((u,w)=>u+Math.trunc(w/d),0),x.reduce((u,w)=>u+roundEven(w,d),0),Math.trunc(sum/d),roundEven(sum,d)];
   for(let i=0;i<policies.length;i++){const z=a[policies[i]],err=results[i]*d-sum;z.histories++;z.sumNumeratorError+=err;if(err===0)z.exact++;else{z.nonzero++;if(err>0)z.positiveError++;else z.negativeError++}if(Math.abs(err)>z.maxAbsNumeratorError){z.maxAbsNumeratorError=Math.abs(err);z.witness={d,x,sum,result:results[i],errorNumerator:err}}}
   if(Math.abs(results[2]*d-sum)>=d||2*Math.abs(results[3]*d-sum)>d)throw Error("end rounding bound");
 }
 for(const z of Object.values(a))if(z.histories!==78125||z.sumNumeratorError!==0||z.exact+z.nonzero!==z.histories||z.positiveError+z.negativeError!==z.nonzero)throw Error("partition or symmetry");
 return {policies:a,histories:78125,evaluations:312500};
}
console.log(JSON.stringify(study(),null,2));
