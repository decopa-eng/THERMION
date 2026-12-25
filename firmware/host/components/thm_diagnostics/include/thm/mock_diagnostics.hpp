#pragma once
#include "thm/diagnostic_contracts.hpp"
namespace thm {
// Passive, fixed-capacity, serialized host fixture. No callbacks to control,
// storage, network, actuator or safety. No strings or opaque payloads.
class MockDiagnostics final {
    ClockPort clock_;
    std::uint64_t session_;
    std::array<DiagnosticEvent,diagnostic_capacity> events_{};
    std::size_t head_{}, count_{};
    std::uint64_t sequence_{},evicted_{},rejected_{};
    std::optional<Tick> last_now_{};
    bool terminal_{},saturated_{};
    void increment(std::uint64_t& counter) noexcept;
    [[nodiscard]] std::optional<Tick> time() noexcept;
public:
    explicit MockDiagnostics(ClockPort c,std::uint64_t session) noexcept
        :clock_(c),session_(session),terminal_(session==0){}
    MockDiagnostics(MockDiagnostics const&)=delete;
    MockDiagnostics& operator=(MockDiagnostics const&)=delete;
    [[nodiscard]] DiagnosticStatus record(DiagnosticSignal signal,MockFaultMask reasons=0) noexcept;
    [[nodiscard]] DiagnosticSnapshot snapshot(std::optional<DiagnosticCursor> cursor={}) noexcept;
};
}
