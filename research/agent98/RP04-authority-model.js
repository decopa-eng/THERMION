"use strict";
// Original non-actuating review model; not a controller.
function study(){
 const events=["revoke","recover","freshGrant","oldComplete","newComplete","secondFault","oldReport"];
 function* perm(a,p=[]){if(!a.length){yield p;return}for(let i=0;i<a.length;i++)yield*perm(a.filter((_,k)=>k!==i),[...p,a[i]])}
 const policies=["unconditional","permissionOnly","identityAndPermission"],rows=Object.fromEntries(policies.map(p=>[p,{decisions:0,falseAccept:0,falseReject:0,oldAcceptedAfterRearm:0}]));let schedules=0;
 const witnesses={};
 for(const s of perm(events)){const ix=k=>s.indexOf(k);if(!(ix("revoke")<ix("recover")&&ix("recover")<ix("freshGrant")&&ix("freshGrant")<ix("newComplete")&&ix("freshGrant")<ix("secondFault")&&ix("oldComplete")<ix("oldReport")))continue;
  schedules++;let permitted=true,epoch=1,ready=true;
  for(let i=0;i<s.length;i++){const event=s[i];if(event==="revoke"){permitted=false;ready=false;epoch++}else if(event==="recover"){ready=true}else if(event==="freshGrant"){if(!ready)throw Error("causal fixture");permitted=true;epoch++}else if(event==="secondFault"){permitted=false;epoch++}else if(event==="oldComplete"||event==="newComplete"){
    const identity=event==="oldComplete"?1:3;const expected=event==="oldComplete"?i<ix("revoke"):i<ix("secondFault");
    for(const p of policies){const accept=p==="unconditional"?true:p==="permissionOnly"?permitted:permitted&&identity===epoch;const r=rows[p];r.decisions++;r.falseAccept+=accept&&!expected;r.falseReject+=!accept&&expected;if(event==="oldComplete"&&i>ix("freshGrant")&&accept)r.oldAcceptedAfterRearm++;if(accept&&!expected&&!witnesses[p])witnesses[p]={sequence:s,event};}
  }}
 }
 if(!schedules||rows.identityAndPermission.falseAccept||rows.identityAndPermission.falseReject||rows.permissionOnly.falseAccept===0||Object.values(rows).some(x=>x.decisions!==2*schedules))throw Error("oracle");
 return {schedules,rows,witnesses,scope:"Invented non-actuating completion labels; initial authorization exists. Causal constraints fixed, second fault after fresh grant, report after old completion. No real concurrency, physical effect, product command semantics, time or selected implementation."}
}
console.log(JSON.stringify(study(),null,2));
