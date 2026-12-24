# Stage 105 — TLS first-use publication and failure ownership boundary

Agent 00 / 2026-12-24. Baseline bf6a63bda58babcb19a266d62979c521e032a10f. Extends THM-A00-FIND-104-01, Stage 104, and actual Stage 102 provider attribution. [Structured evidence](task-tls-first-use-evidence.json). Independent research only.

## Target scheduling boundary

Pinned SDK 051e4c4eb20346e043cdd47bc388fde75ff8af63. The ESP32-C3 SOC capability header declares one CPU core (soc_caps.h line 142). The RISC-V esp_cpu_compare_and_set delegates to rv_utils_compare_and_set (cpu.c lines 196 onward). The latter has a native atomic instruction branch and a non-atomic-ISA single-core branch that masks interrupts during the compare/store and restores the prior interrupt state before returning (rv_utils.h lines 513 onward). Stage 102 selected multilib is rv32imc_zicsr_zifencei/ilp32/no-rtti. The inspected source supports the distinction between atomic claim and callback completion: pthread_once invokes its initialization callback after compare-and-set returns, not inside that helper's interrupt-masked region. A single core does not itself prove non-preemptible first-use initialization. Actual generated CPU object, scheduler trace and task-priority reachability not verified in this stage.

## Failure ownership boundaries

Exact compiler fallback source (Espressif GCC commit 0dbf584943ac179894690b389f3a37926bb4cd33, libstdc++-v3/libsupc++/atexit_thread.cc lines 125–213) calls the key initialization function, allocates a cleanup node, and publishes the node using the per-thread key. Selected key-creation and value-publication return statuses are not explicitly consumed in this source. The SDK key creation may return ENOMEM, and setspecific may reject a missing key or return ENOMEM during list-head/value-entry allocation. The list head may already be attached to the task when value-entry allocation fails. That attached empty list head is not equivalent to the separately allocated, unpublished C++ cleanup node.

The SDK heap abort-on-allocation-failure configuration defaults off in the pinned Kconfig; a generated target profile may differ. An aborting path is outside the returning-failure model below. Neither nothrow allocation semantics nor actual key reuse, reachability or leak are proven by this audit.

THM-A00-FIND-104-01 refined: the CAS helper's narrow protection does not encompass the callback. THM-A00-FIND-105-01: conditional failure ownership review — if the selected fallback successfully allocates a cleanup node but its key publication fails and no other owner exists, the selected source does not visibly reclaim the node or return publication failure. This is a source/abstract witness, not a reproduced SDK defect or actual memory leak.

## Independent abstract model

Three key states (ready/not published/allocation failed), two node allocation outcomes, and four abstract value-publication outcomes (existing/new success/head allocation failure/entry allocation failure) yield 24 Cartesian combinations. Some value outcomes are masked when a key or node precondition fails; these are deliberately counterfactual input combinations, not 24 distinct reachable SDK paths. Assume returning allocation failure, no key reuse, no other owner and no concurrent modification of the same task value list.

Executed connector-side enumeration and ownership reconciliation: 24 combinations, 2 successful publication combinations, 10 allocated-node/nonpublication witnesses with abstract success status, and 0 unowned nodes under an explicitly checked-release abstract policy. Counts are not probabilities or real SDK test results. The alternative model demonstrates a desired ownership invariant only; it is not a proposed replacement for the SDK implementation. [Original replay](../tools/verify_agent00_tls_first_use_model.py) registered as a standalone reproducer, not run in hosted CI this stage.

## Existing upstream tests and acceptance

Pinned pthread local-storage test source includes a 16-thread repeated-access stress fixture with a key created before thread startup (lines 137–174), and a bounded re-registration destructor fixture with four keys and 17 re-registrations (lines 176–263). These exercise different lifecycle scenarios; neither source excerpt demonstrates first-use key publication race or allocation-fault acceptance. No upstream test executed.

Independent future tests should distinguish first-use claim/completion, successful key initialization, key allocation rejection, list-head allocation rejection, value-entry rejection, destructor registration and explicit task cleanup. Verify actual provider, allocation policy and runtime before claiming a defect or optimization. Do not disable safety protections, introduce firmware patches, or repeat historical object experiments without a specific dependency.

Nine pinned source files reviewed, 24 abstract combinations executed connector-side; the prior verified CI count 7,477, five target objects and one partial link remain unchanged. No new OEM binary scan, target execution, deployment, measured Flash/RAM/CPU savings or physical P0 closure. Independent Clean-Room Firmware mandatory.
