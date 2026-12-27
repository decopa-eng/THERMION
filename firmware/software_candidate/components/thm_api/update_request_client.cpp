#include "thm/update_request_client.hpp"
namespace thm::candidate {
std::optional<FlashTicket> UpdateRequestClient::submit(UpdateRequest const& r,std::optional<Tick> now) const noexcept {
    return update_.request(r,now);
}
}
