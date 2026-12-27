#include "thm/wifi_setup_client.hpp"
namespace thm::candidate {
WifiSetupResult WifiSetupClient::start(WifiSetupRequest const& r,std::optional<NetworkTick> n) const noexcept {
    return setup_.context&&setup_.start?setup_.start(setup_.context,r,n):WifiSetupResult::refused;
}
WifiSetupResult WifiSetupClient::confirm(std::uint64_t s,std::optional<NetworkTick> n) const noexcept {
    return setup_.context&&setup_.confirm?setup_.confirm(setup_.context,s,n):WifiSetupResult::refused;
}
WifiSetupResult WifiSetupClient::cancel(std::uint64_t s,std::optional<NetworkTick> n) const noexcept {
    return setup_.context&&setup_.cancel?setup_.cancel(setup_.context,s,n):WifiSetupResult::refused;
}
WifiSetupResult WifiSetupClient::poll(std::optional<NetworkTick> n) const noexcept {
    return setup_.context&&setup_.poll?setup_.poll(setup_.context,n):WifiSetupResult::refused;
}
}
