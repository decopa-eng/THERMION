#pragma once
#include "thm/update_request.hpp"
namespace thm::candidate {
// Typed API boundary only: authorization is rechecked by update/maintenance.
// No remote endpoint, parser, automatic retry, or direct storage access.
class UpdateRequestClient final {
    UpdateRequestPort update_;
public:
    explicit UpdateRequestClient(UpdateRequestPort u) noexcept:update_(u){}
    [[nodiscard]] std::optional<FlashTicket> submit(UpdateRequest const&,std::optional<Tick>) const noexcept;
};
}
