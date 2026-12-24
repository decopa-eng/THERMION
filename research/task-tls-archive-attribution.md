# Stage 102 — Exact target TLS archive provider attribution experiment

Agent 00 / 2026-12-24. Starting THERMION snapshot 08e91beb28be14a3ffcd1e95772c46fe7953cbfe. Extends [Stage 99 actual object evidence](agent00-stage99-tls-ci-result.json) and [Stage 101 provider source review](task-cpp23-destructor-provider.md). No OEM code transfer, product implementation, final application link or execution.

## Distinct unresolved question

The verified Stage 99 dynamic TLS object contains 118 B executable input sections, 5 B TLS and four undefined symbols, including __cxa_thread_atexit. Stage 101 confirmed exact compiler source candidates and conditional fallback ownership. Neither establishes which archive actually exports the symbol in the exact target toolchain, the selected multilib or transitive dependencies. Agent 02 R022 already established that default GCC libc lookup can identify the wrong archive under Picolibc, and that executable specs are not appropriate for an ET_REL experiment. Reuse that distinction, do not repeat the libc comparison.

## Original experiment and acceptance

- Use the pinned official SDK container, exact SDK commit, generated ESP32-C3 Picolibc configuration and effective GNU C++23 flags.
- Recompile only the dynamic root from Stage 99; require its observed executable and TLS section sizes and registration dependency. No repetition of the other four profiles.
- Query the actual multilib and relevant generated C++ macros. Inspect exact candidate libstdc++, libsupc++ and explicit Picolibc archives by SHA-256 and defined symbols. Record alternative implementation-symbol exports separately.
- Prefer the libstdc++ candidate if it defines the exact symbol. Extract only the uniquely identified archive member, inspect its ELF format, allocated sections, dependencies and SHA-256. Explicit raw relocatable link of the root and that single member must resolve the registration symbol, preserve non-executable ET_REL format and reveal remaining dependencies. This does not assert the final SDK link selects the same member or performs the same section elimination.
- No final executable, image, runtime, or publication of binary artifacts. No product configuration change.

[Reproducer](../tools/verify_agent00_tls_provider.py), [free hosted CI](../.github/workflows/agent00-stage102-provider.yml). Experiment registered; actual runner result must be recorded before attributing a specific provider or section cost. Stage 101 cumulative 7,477 static/source/abstract records and five separate verified target object profiles unchanged. All physical P0 gates remain open.

**Result:** run 51572855506 succeeded, all acceptance assertions passed. [Actual receipt](agent00-stage102-provider-ci-result.json); [Stage 103 interpretation](task-tls-placement-compatibility.md). No final link or runtime.
