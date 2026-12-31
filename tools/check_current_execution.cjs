"use strict";
// Static continuity check, not a CI runner or an acceptance authority.
// The live revision is compared with the tracked integration receipt
// inventory, rather than a hard-coded revision or an old plan milestone.
function validateCurrentExecution(m, files, load, phaseIds) {
 const errors=[],eq=(a,b,n)=>{if(a!==b)errors.push(n+": "+JSON.stringify(a)+" != "+JSON.stringify(b));};
 const o=m.active_software_first,e=o?.current_execution;
 if(!e||!m.next||!m.historical_next)return ["missing live or historical execution index"];
 const sha=x=>typeof x==="string"&&/^[0-9a-f]{40}$/.test(x)&&x!=="0".repeat(40);
 const same=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const receipts=[...files].map(p=>({p,match:p.match(/^spec\/review\/CANDIDATE-.*-REV(\d+)(-VERIFIED)?\.json$/)})).filter(x=>x.match).map(x=>({p:x.p,revision:Number(x.match[1]),verified:!!x.match[2]}));
 const latest=verified=>Math.max(0,...receipts.filter(x=>x.verified===verified).map(x=>x.revision));
 const readReceipt=(p,revision,verified)=>{
   const found=receipts.find(x=>x.p===p&&x.revision===revision&&x.verified===verified);
   if(!found){errors.push("missing or mismatched receipt "+p);return {};}
   let r;try{r=load(p);}catch{errors.push("invalid receipt "+p);return {};}
   if(!r||typeof r!=="object"){errors.push("invalid receipt object "+p);return {};}
   eq(r.revision,revision,"receipt revision "+p);
   for(const k of ["physical_operation_authorized","product_acceptance","independent_acceptance"])eq(r[k],false,"receipt "+k);
   return r;
 };
 eq(o.policy,"THM-POL-002","active policy");
 eq(o.revision,e.candidate_revision,"active revision");
 eq(e.candidate_revision,latest(false),"latest candidate revision");
 eq(e.latest_verified_revision,latest(true),"latest verified revision");
 eq(e.latest_verified_revision<=e.candidate_revision,true,"verified not ahead of candidate");
 eq(sha(e.candidate_input_commit),true,"candidate input commit");
 eq(sha(e.latest_verified_commit),true,"verified commit");
 const c=readReceipt(e.candidate_receipt,e.candidate_revision,false);
 eq(c.input_commit,e.candidate_input_commit,"candidate input binding");
 const v=readReceipt(e.latest_verified_receipt,e.latest_verified_revision,true);
 eq(v.conclusion,"success","verified conclusion");
 eq(v.tested_commit,e.latest_verified_commit,"verified commit binding");
 const verifiedCandidate=typeof v.candidate_receipt==="string"?v.candidate_receipt:v.candidate_receipt?.path;
 eq(receipts.some(x=>x.p===verifiedCandidate&&x.revision===e.latest_verified_revision&&!x.verified),true,"verified candidate receipt");
 eq(e.candidate_status,e.latest_verified_revision===e.candidate_revision?"VERIFIED_SCOPED":"PENDING_EXACT_CI","candidate status");
 if(e.candidate_status==="VERIFIED_SCOPED"){
   eq(sha(e.candidate_commit),true,"verified candidate commit identity");
   eq(e.candidate_commit,e.latest_verified_commit,"verified candidate commit");
   eq(verifiedCandidate,e.candidate_receipt,"verified candidate binding");
 }else{
   // A candidate cannot include the SHA of the commit that introduces
   // itself. Null is required until that exact identity is known.
   eq(e.candidate_commit===null||sha(e.candidate_commit),true,"pending candidate commit");
   eq(c.previous_verified,e.latest_verified_receipt,"previous verified receipt");
 }
 const native=v.native?.jobs||[];
 eq(native.length,2,"native profiles");
 eq(native.some(x=>x.sanitizers==="ON")&&native.some(x=>x.sanitizers==="OFF"),true,"distinct native profiles");
 eq(Number.isSafeInteger(e.verified_ci?.native_checks_per_profile)&&e.verified_ci.native_checks_per_profile>0,true,"positive native count");
 eq(native.every(x=>x.checks===e.verified_ci?.native_checks_per_profile&&x.passed===x.checks),true,"native result count");
 eq(v.native?.combined_checks,2*e.verified_ci?.native_checks_per_profile,"combined native count");
 eq(v.native?.exact_checkout_verified,true,"native checkout");
 eq(v.linux_runtime?.exact_checkout_verified,true,"SDK Linux source checkout");
 eq(v.linux_runtime?.checks,e.verified_ci?.sdk_linux_cases+"/"+e.verified_ci?.sdk_linux_cases,"SDK Linux result count");
 // Build-only changes may retain an existing exact SDK Linux run. This
 // is explicitly distinct from an execution at the latest candidate.
 // Check recorded lineage and scope; static validation cannot itself
 // verify a remote Git diff or job log.
 const carried=v.linux_runtime?.reused_from;
 if(carried){
   const previous=readReceipt(carried.receipt,carried.revision,true);
   eq(carried.revision<e.latest_verified_revision,true,"carried SDK older revision");
   eq(previous.tested_commit,carried.commit,"carried SDK commit");
   eq(v.linux_runtime.tested_commit,carried.commit,"carried SDK tested commit");
   eq(previous.linux_runtime?.run_id,v.linux_runtime.run_id,"carried SDK run");
   eq(previous.linux_runtime?.job_id,v.linux_runtime.job_id,"carried SDK job");
   eq(previous.linux_runtime?.checks,v.linux_runtime.checks,"carried SDK results");
   eq(previous.linux_runtime?.exact_checkout_verified,true,"carried SDK original checkout");
   eq(previous.linux_runtime?.reused_from===undefined,true,"carried SDK direct source");
   const paths=carried.changed_paths;
   const targetEntry="firmware/candidate_signed_exchange/main/selected_runtime.cpp";
   const targetOnly=Array.isArray(paths)&&paths.includes(targetEntry);
   const samplerPaths=["firmware/sdk_wifi_probe/sdk_resource_sample.cpp",
     "firmware/sdk_wifi_probe/sdk_resource_sample.hpp","firmware/sdk_wifi_probe/host_tests/resource_tests.cpp"];
   const resourceSamplerOnly=Array.isArray(paths)&&samplerPaths.some(p=>paths.includes(p));
   eq(carried.scope,resourceSamplerOnly?(targetOnly?"UNCHANGED_SDK_LINUX_INPUTS_EXCLUDED_C3_ENTRY_AND_RESOURCE_SAMPLER":"UNCHANGED_SDK_LINUX_INPUTS_EXCLUDED_RESOURCE_SAMPLER"):
      (targetOnly?"UNCHANGED_SDK_LINUX_INPUTS_TARGET_ENTRY_ONLY":"UNCHANGED_SDK_LINUX_INPUTS_BUILD_AUDIT_ONLY"),"carried SDK scope");
   if(resourceSamplerOnly){
     // The standalone Linux project does not stage the ESP heap sampler or
     // host fake-SDK tests. Require both unchanged input declarations, not
     // merely a file extension or an unverified assertion of equivalence.
     const exclusion=carried.resource_sampler_exclusion;
     eq(exclusion?.manifest_path,"firmware/candidate_signed_exchange/tls_linux/main/CMakeLists.txt","carried sampler manifest path");
     eq(exclusion?.workflow_path,".github/workflows/software-sdk-tls-runtime.yml","carried sampler workflow path");
     eq(sha(exclusion?.manifest_before)&&exclusion.manifest_before===exclusion.manifest_after,true,"carried sampler unchanged manifest");
     eq(sha(exclusion?.workflow_before)&&exclusion.workflow_before===exclusion.workflow_after,true,"carried sampler unchanged workflow");
     eq(exclusion?.sampler_and_fake_tests_absent,true,"carried sampler excluded from Linux build/staging");
   }
   if(targetOnly){
     // Only the ESP target entry is excluded from the explicit Linux source list.
     // Record the unchanged manifest identity at both endpoints; this is
     // evidence lineage, not an automatic proof of the remote build graph.
     const exclusion=carried.target_entry_exclusion;
     eq(exclusion?.path,"firmware/candidate_signed_exchange/tls_linux/main/CMakeLists.txt","carried SDK source manifest");
     eq(sha(exclusion?.source_blob)&&exclusion.source_blob===exclusion.target_blob,true,"carried SDK unchanged source manifest");
     eq(exclusion?.selected_entry_absent,true,"carried SDK selected entry excluded");
   }
   const permitted=new Set([...samplerPaths,".github/workflows/software-signed-exchange.yml",
      "firmware/candidate_signed_exchange/audit_selected_runtime.py",
      "firmware/candidate_signed_exchange/selected_image_fit.py",
      "firmware/candidate_signed_exchange/selected_image_identity.py",
      "firmware/candidate_signed_exchange/test_selected_image_fit.py",
      // Selected C3 build-only inventory; not staged in SDK Linux runtime.
      "firmware/candidate_signed_exchange/selected_dependency_inventory.py",
      "firmware/candidate_signed_exchange/test_selected_dependency_inventory.py",
      "firmware/candidate_signed_exchange/selected_archive_occurrences.py",
      "firmware/candidate_signed_exchange/selected_retained_inputs.py",
      "firmware/candidate_signed_exchange/test_selected_retained_inputs.py",
      "firmware/candidate_signed_exchange/selected_quarantine_package.py",
      "firmware/candidate_signed_exchange/test_selected_quarantine_package.py",
      // Top-level ESP32-C3 defaults and reproducibility evidence are absent from the Linux project inputs.
      "firmware/candidate_signed_exchange/sdkconfig.defaults",
      "firmware/candidate_signed_exchange/selected_reproducibility.py",
      "firmware/candidate_signed_exchange/test_selected_reproducibility.py",
      // Host build/recovery driver and instructions are not Linux SDK runtime inputs.
      "firmware/candidate_signed_exchange/selected_build.py",
      "firmware/candidate_signed_exchange/selected_metrics_cost.py",
      "firmware/candidate_signed_exchange/test_selected_metrics_cost.py",
      "firmware/candidate_signed_exchange/CMakeLists.txt",
      "firmware/candidate_signed_exchange/main/CMakeLists.txt",
      "firmware/candidate_signed_exchange/test_selected_build.py",
      "firmware/candidate_signed_exchange/README.md",
      // Build evidence parsers and this documentation-only lineage guard.
      // No shared application code or SDK Linux workflow inputs allowed.
      "firmware/candidate_signed_exchange/stack_evidence.py",
      "firmware/candidate_signed_exchange/test_stack_evidence.py",
      "tools/check_current_execution.cjs","tools/check_documentation_consistency.cjs",
      "CURRENT-PROJECT.json","PROJECT-STATE.md","DEVELOPMENT-BACKLOG.md"]);
   eq(Array.isArray(paths)&&paths.length>0&&new Set(paths).size===paths.length&&
      paths.every(p=>permitted.has(p)||(targetOnly&&p===targetEntry)||/^spec\/review\/CANDIDATE-.*-REV\d+(-VERIFIED)?\.json$/.test(p)),
      true,"carried SDK build-only path inventory");
 }else if(v.linux_runtime?.tested_commit!==undefined)
   eq(v.linux_runtime.tested_commit,v.tested_commit,"SDK exact commit binding");
 eq(v.target?.exact_checkout_verified,true,"target checkout");
 eq(v.target?.first_party_units,e.verified_ci?.isolated_target_units,"target source units");
 eq(v.target?.runtime_executed,false,"target link not runtime");
 eq(v.workflows?.success,e.verified_ci?.workflows,"verified workflow count");
 eq(v.workflows?.total,v.workflows?.success,"all verified workflows");
 eq(v.workflows?.run_ids?.length,v.workflows?.total,"workflow identity count");
 eq(m.historical_next.stage,"WF-04","historical foundation");
 eq(m.next.source,"active_software_first.current_execution","live pointer");
 eq(m.next.stage,e.primary_phase,"primary phase");
 eq(m.next.priority,e.next_executable_action,"next action");
 eq(o.next,e.next_executable_action,"overlay next action");
 const active=Array.isArray(e.active_phases)?e.active_phases:[];
 eq(active.length>0&&new Set(active).size===active.length&&active.includes(e.primary_phase)&&active.every(x=>phaseIds.includes(x)),true,"active phase IDs");
 eq(same(m.next.parallel,active.filter(x=>x!==e.primary_phase)),true,"parallel phase pointer");
 eq(active.some(x=>["WF-05","WF-16","WF-17","WF-18","WF-21","WF-22"].includes(x)),false,"physical/release phase not active software");
 eq(o.historical_overlay_revision,360,"historical integration snapshot");
 eq(o.historical_integration_through_rev360?.challenge_listener?.receipt,"spec/review/CANDIDATE-CHALLENGE-LISTENER-REV360-VERIFIED.json","historical receipt retained");
 eq(o.scoped_offline_evidence?.assertions_per_profile,6851,"offline evidence scope");
 eq(o.scoped_offline_software?.total,25,"offline denominator");eq(o.scoped_offline_software?.closed,25,"offline closure");eq(o.scoped_offline_software?.remaining,0,"offline remainder");
 eq(o.original_product_tasks,m.counts.tasks,"product denominator");eq(o.product_tasks_closed,m.counts.product_tasks_closed,"product closure");
 const a=e.int_344?.A,b=e.int_344?.B,s=e.int_344?.C;
 eq(a?.software_status,"VERIFIED_SCOPED","A software");eq(a?.receipt,"spec/review/CANDIDATE-TARGET-LINK-REV344-VERIFIED.json","A evidence");
 const aReceipt=readReceipt(a?.receipt,344,true);
 eq(aReceipt.next_actions?.find(x=>x.id==="INT-344-A")?.status,"DONE","A original closure");
 eq(aReceipt.result?.scope,"ADVISORY_PARSER_AND_SESSION_LINK_ONLY","A target link scope");
 eq(aReceipt.ci?.jobs?.length===3&&aReceipt.ci.jobs.every(x=>x.conclusion==="success"&&x.checkout_verified===true),true,"A exact CI");
 eq(b?.software_status,"IN_PROGRESS","B software");eq(b?.latest_verified_receipt,e.latest_verified_receipt,"B latest receipt");
 if(!s){errors.push("missing INT-344-C");return errors;}
 eq(s.software_status,"VERIFIED_SCOPED","C scoped software");
 eq(s.query_builder?.status,"VERIFIED_SCOPED","C query software");
 eq(s.query_builder?.receipt,"spec/review/CANDIDATE-API-TARGET-REV345-VERIFIED.json","C query evidence");
 const q=readReceipt(s.query_builder?.receipt,345,true);
 eq(q.next_actions?.find(x=>x.id==="INT-344-C")?.status,"DONE","C original query closure");
 eq(q.result?.scope,"API_PREAUTH_SOCKET_AND_SNAPMAKER_QUERY_LINK_ONLY","C query scope");
 eq(s.local_transport?.status,"VERIFIED_SCOPED","C local software");
 eq(s.local_transport?.receipt,"spec/review/CANDIDATE-SNAPMAKER-LOCAL-CONNECT-REV515-VERIFIED.json","C local evidence");
 const local=readReceipt(s.local_transport?.receipt,515,true);
 eq(local.task,"INT-344-C","C local task");
 eq(local.conclusion,"success","C local conclusion");
 eq(local.target?.runtime_executed,false,"C local target link only");
 eq(local.target?.authentication_admitted,false,"C authentication not admitted");
 eq(s.external_transport?.software_status,"OPEN_NOT_ADMITTED","C external software");
 eq(s.field_acceptance?.status,"DEFERRED_NOT_VERIFIED","C field status");
 for(const k of ["physical_operation_authorized","product_acceptance","independent_acceptance"])eq(s[k],false,"C "+k);
 eq(files.has(e.continuity_audit?.receipt),true,"continuity receipt");
 eq(files.has(e.continuity_audit?.guard),true,"continuity guard");
 return errors;
}
module.exports={validateCurrentExecution};
