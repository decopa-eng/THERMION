#include "web_worker_channel.hpp"
namespace thm::qualification {
void WebWorkerChannel::request_stop() noexcept {
    if(stop_state()==WebWorkerStop::running)
        stop_.store(WebWorkerStop::requested,std::memory_order_release);
}
WebWorkerStop WebWorkerChannel::stop_state() const noexcept {
    return stop_.load(std::memory_order_acquire);
}
}
