"use strict";
// Original abstract resource accounting, not SDK execution or an implementation patch.
function study(){
 // Abstract allocation ownership only, no SDK code executed.
 const paths=["first_allocation_failure","local_semaphore_failure","second_allocation_failure","callback_failure","normal"];
 const rows=[];
 for(const owner of ["local","borrowed"])for(const path of paths){
  if(owner==="borrowed"&&path==="local_semaphore_failure")continue;
  for(const policy of ["observed_explicit_cleanup","all_owned_resources_cleanup"]){
   const live=new Set(),released=[],acquired=[];
   function get(r){if(live.has(r))throw Error("duplicate");live.add(r);acquired.push(r)}
   function put(r){if(!live.delete(r))throw Error("invalid release");released.push(r)}
   if(path!=="first_allocation_failure"){
    get("descriptor_array");
    if(path==="local_semaphore_failure"){put("descriptor_array")}
    else{
     if(owner==="local")get("owned_semaphore");
     if(path==="second_allocation_failure"){
      put("descriptor_array");
      if(owner==="local"&&policy==="all_owned_resources_cleanup")put("owned_semaphore");
     }else{
      get("driver_args");
      if(owner==="local")put("owned_semaphore");
      put("descriptor_array");put("driver_args");
     }
    }
   }
   if(acquired.length!==released.length+live.size)throw Error("conservation");
   rows.push({owner,path,policy,acquired,released,residual:[...live]});
  }
 }
 const observed=rows.filter(r=>r.policy==="observed_explicit_cleanup"&&r.residual.length);
 const alternative=rows.filter(r=>r.policy==="all_owned_resources_cleanup"&&r.residual.length);
 if(rows.length!==18||observed.length!==1||observed[0].owner!=="local"||observed[0].path!=="second_allocation_failure"||alternative.length)throw Error("ownership oracle");
 return {rows,observedResidualPaths:observed.length,alternativeResidualPaths:alternative.length};
}
console.log(JSON.stringify(study(),null,2));
