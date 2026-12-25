#pragma once
#include "sacp_frame.hpp"
#include "printer_observation.hpp"
#include <array>

namespace thm::printer_mock {
inline constexpr std::uint32_t sacp_stream_revision=1;
enum class StreamState : std::uint8_t { ignored, waiting, ready, retired };
struct StreamFeed {
    StreamState state{};
    // Caller retains unconsumed suffix; no internal multi-frame queue.
    std::size_t consumed{};
};
// Serialized offline receiver; session labels/time supplied by external owner.
// One fixed frame buffer, no resync after ambiguity, no I/O or authorization.
class SacpStream final {
    std::array<std::uint8_t,sacp_frame_cap> bytes_{};
    std::optional<Session> session_{};
    std::size_t used_{},expected_{};
    std::uint64_t generation_floor_{},last_now_{},timeout_{},deadline_{};
    bool has_time_{};
    bool advance(std::uint64_t now) noexcept;
    void clear_frame() noexcept;
    [[nodiscard]] bool ready() const noexcept {return expected_!=0&&used_==expected_;}
public:
    SacpStream() noexcept=default;
    SacpStream(SacpStream const&)=delete;
    SacpStream& operator=(SacpStream const&)=delete;
    [[nodiscard]] bool begin(Session const&,std::uint64_t now,std::uint64_t timeout) noexcept;
    void retire() noexcept;
    [[nodiscard]] StreamState poll(Session const&,std::uint64_t now) noexcept;
    [[nodiscard]] StreamFeed feed(Session const&,std::span<std::uint8_t const>,std::uint64_t now) noexcept;
    // Copy only a validated complete frame to caller-owned memory, once.
    // Too-small output unchanged; a retry remains subject to the deadline.
    [[nodiscard]] std::optional<std::size_t> take(Session const&,std::span<std::uint8_t>,std::uint64_t now) noexcept;
};
}
