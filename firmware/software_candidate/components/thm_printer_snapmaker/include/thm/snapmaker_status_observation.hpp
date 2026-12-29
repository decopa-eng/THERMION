#pragma once
#include "thm/native_advisory_contract.hpp"
#include "thm/http_response_reader.hpp"
#include "thm/network_session_owner.hpp"
#include <string_view>
namespace thm::candidate {
inline constexpr std::string_view snapmaker_status_query="/api/v1/status";
// A local selection, not authentication or proof of actual toolhead identity.
enum class SnapmakerProfile : std::uint8_t { unconfirmed, legacy_printing_only };
struct SnapmakerStatusObservation {
    std::optional<pa::PrinterActivity> activity{};
    std::optional<std::uint16_t> progress{};
};
// Read-only HTTP result subset. No commands, source authentication or chamber inference.
[[nodiscard]] std::optional<SnapmakerStatusObservation> decode_snapmaker(std::string_view,SnapmakerProfile) noexcept;
class SnapmakerStatusOwner final {
    NetworkStatusPort network_;
    HttpSessionOwner session_;
    pa::AdvisoryConfig const config_;
    SnapmakerProfile const profile_;
    pa::PrinterAdvisoryModel model_;
    std::optional<NetworkIdentity> id_{};
    std::optional<pa::PrinterSession> printer_{};
    std::optional<NetworkTick> last_now_{};
    NetworkTick expiry_{};
    std::uint64_t revision_{};
    bool terminal_{};
    void retire(NetworkTick) noexcept;
    [[nodiscard]] bool sync(std::optional<NetworkTick>) noexcept;
public:
    SnapmakerStatusOwner(NetworkStatusPort,pa::AdvisoryConfig,SnapmakerProfile) noexcept;
    SnapmakerStatusOwner(SnapmakerStatusOwner const&)=delete;
    SnapmakerStatusOwner& operator=(SnapmakerStatusOwner const&)=delete;
    [[nodiscard]] bool begin(NetworkIdentity,std::uint64_t,NetworkTick,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] SessionResult start(SessionToken,std::size_t,NetworkTick,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] SessionResult fragment(SessionToken,std::size_t,std::span<std::uint8_t const>,bool,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] bool ingest(SessionToken,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] SessionResult notify(SessionToken,bool,std::optional<NetworkTick>) noexcept;
    [[nodiscard]] NetworkTick maximum_age() const noexcept{return config_.maximum_age;}
    [[nodiscard]] NativeAdvisory view(std::optional<NetworkTick>) noexcept;
    [[nodiscard]] AdvisoryPort port() & noexcept;
    AdvisoryPort port() &&=delete;
};
}
