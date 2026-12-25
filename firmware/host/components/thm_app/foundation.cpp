#include "thm/foundation.hpp"
#include "thm/manual_clock.hpp"
#include "thm/runtime.hpp"
int thm::run_foundation_smoke() noexcept {
    thm::ManualClock clock;
    thm::Runtime runtime(clock.port());
    using thm::Result;
    if (runtime.initialize()!=Result::ok || runtime.prepare()!=Result::ok || runtime.start()!=Result::ok ||
        !clock.advance(1) || runtime.step()!=Result::ok || runtime.request_stop()!=Result::ok ||
        runtime.finish_stop()!=Result::ok) return 1;
    return runtime.state()==thm::Lifecycle::stopped && runtime.steps()==1 ? 0 : 2;
}
