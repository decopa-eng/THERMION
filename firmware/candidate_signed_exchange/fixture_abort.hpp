#pragma once
// Host/SDK Linux test-only failure diagnostics. Do not weaken assertions,
// timeout limits or production code. stderr survives an immediate abort.
#include <cstdio>
#include <cstdlib>
#include <source_location>
namespace thm::qualification::test_diagnostic {
[[noreturn]] inline void abort_at(
    std::source_location where=std::source_location::current()) noexcept {
    std::fprintf(stderr,"THERMION_FIXTURE_ABORT %s:%u %s\n",
                 where.file_name(),where.line(),where.function_name());
    std::fflush(stderr);
    std::abort();
}
}
