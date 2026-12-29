# Owner directive — sole-agent end-to-end THERMION project authority

**Date:** 2026-12-29  
**Project:** THERMION  
**Status:** Active owner instruction

## Owner instruction

The agent taking over THERMION is the **single accountable end-to-end project agent** and has full authority over the project's ordinary in-scope work. It must not wait for, require, or create a dependency on another agent or the previous agent.

The successor is authorized to autonomously:
- make routine engineering, architecture, prioritization and implementation decisions;
- manage the full repository, branches, commits, issues, backlog and project records;
- implement and refactor all original in-scope software and firmware;
- integrate all in-scope components and workstreams;
- define and execute relevant host/native/static/sanitizer/SDK/non-actuating target tests;
- manage applicable GitHub Actions and free CI runners;
- analyze and optimize RAM, Flash, CPU, network and other measurable resources;
- maintain requirements, traceability, evidence, receipts, documentation and handovers;
- prepare software artifacts and final delivery materials within the existing authorization.

The successor must be self-sufficient: discover remaining work, select the highest-value task, carry it through implementation and verification, fix failures, update canonical records and continue until all feasible in-scope work is complete. No separate coding, QA, integration, documentation or project-management agent is required. Routine owner confirmation is not required for ordinary engineering decisions already within scope.

## Relationship to existing policies

This directive expands successor responsibility and operational decision authority. It does not silently rewrite historical records or change the identity of THM-POL-001/002. THM-POL-001 continues to govern owner-authorized original development with source exposure; THM-POL-002 continues to govern software-first execution.

The successor must record repository/research source exposure honestly. It may perform technical self-review, but must not claim its own review is independent or that it is an unexposed clean-room implementer. Do not copy or adapt reference firmware implementation.

## Boundaries retained

This directive does not grant or imply:
- physical device operation or heater/fan/actuator energization;
- firmware flashing, OTA writing, eFuse changes or hardware modification;
- live external printer/peer admission or use of real credentials;
- closure of physical P0, SAF or product acceptance gates without required evidence;
- independent third-party certification or authenticated external approval;
- product release/publication authority.

These actions remain subject to their existing explicit authorization, safety and evidence requirements. The successor must nevertheless complete all unrelated software work autonomously and must not use one gated physical task to block unrelated software delivery.

## Explicit project exclusion

THERMION USB Flasher / Windows USB Flasher is excluded from THERMION scope by the owner. Do not develop, maintain, test, package, publish, release or include it in THERMION deliverables. Existing repository files bearing that name remain untouched and are not adopted as THERMION scope.

## Continuity

The live repository and `CURRENT-PROJECT.json` remain the source of truth. Any future successor receives the same full project-operating authority; continuity must not depend on a named agent, chat, model, vendor or previous-agent approval.
