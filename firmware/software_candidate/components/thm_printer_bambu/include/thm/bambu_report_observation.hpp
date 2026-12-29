#pragma once
#include "thm/native_advisory_contract.hpp"
#include "thm/protocol_messages.hpp"
#include "thm/network_session_owner.hpp"
#include <string_view>
namespace thm::candidate {
inline constexpr std::size_t bambu_serial_limit=32;
struct BambuReportObservation {
    std::optional<pa::PrinterActivity> activity{};
    std::optional<std::uint16_t> progress{};
};
// Read-only MQTT report subset. No commands, source authentication or chamber inference.
[[nodiscard]] std::optional<BambuReportObservation> decode_bambu_report(std::string_view) noexcept;
class BambuReportOwner final {
    NetworkStatusPort network_;
    MqttSessionOwner session_;
    std::array<char,47> topic_{};
    std::size_t topic_size_{};
    pa::AdvisoryConfig const config_;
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
    BambuReportOwner(NetworkStatusPort,pa::AdvisoryConfig,std::string_view serial) noexcept;
    BambuReportOwner(BambuReportOwner const&)=delete;
    BambuReportOwner& operator=(BambuReportOwner const&)=delete;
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
