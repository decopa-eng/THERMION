#pragma once
#include <cstdint>
#include <optional>

namespace thm::printer_mock {
inline constexpr std::uint32_t contract_revision=3;
// Opaque fixture identity, no actual provider dialect or discovery trust.
struct Session {
    std::uint64_t generation{},provider{},peer{},model{},firmware{};
    constexpr bool operator==(Session const&) const noexcept=default;
};
enum class Evidence : std::uint8_t { unknown, verified, rejected };
struct Capabilities { bool job{},chamber_temperature{}; };
struct Context {
    Session session{};
    Evidence identity{},capabilities{};
    Capabilities supported{};
    std::uint64_t job_max_age{},temperature_max_age{};
};
enum class Job : std::uint8_t { off, idle, printing, paused, complete, fault, cancelled, stopped };
enum class InputKind : std::uint8_t { value, null_value, invalid };
enum class FieldState : std::uint8_t { unavailable, unsupported, missing, null_value, invalid, stale, value };
template<class T> struct Sample {
    std::uint64_t sequence{},observed_at{};
    InputKind kind{};
    std::optional<T> value{};
};
template<class T> struct FieldView {
    FieldState state{FieldState::unavailable};
    std::optional<T> value{};
    std::optional<std::uint64_t> observed_at{};
};
struct Patch {
    std::optional<Sample<Job>> job{};
    // Explicit signed millidegrees Celsius; no thermal-control limits inferred.
    std::optional<Sample<std::int32_t>> chamber_millicelsius{};
};
enum class FieldResult : std::uint8_t { omitted, ignored, accepted, invalid };
struct ApplyResult {
    FieldResult job{},chamber_temperature{};
};
struct View {
    std::optional<Session> session{};
    FieldView<Job> job{};
    FieldView<std::int32_t> chamber_millicelsius{};
};
// Serialized, isolated advisory observation owner. No command or output port.
class Observer final {
    std::optional<Context> context_{};
    std::uint64_t highest_generation_{},last_now_{},session_start_{};
    bool has_time_{};
    std::optional<Sample<Job>> job_{};
    std::optional<Sample<std::int32_t>> temperature_{};
    bool clock(std::uint64_t now) noexcept;
public:
    Observer() noexcept=default;
    Observer(Observer const&)=delete;
    Observer& operator=(Observer const&)=delete;
    [[nodiscard]] bool begin(Context const&,std::uint64_t now) noexcept;
    void retire() noexcept;
    [[nodiscard]] ApplyResult apply(Session const&,Patch const&,std::uint64_t now) noexcept;
    [[nodiscard]] View observe(std::uint64_t now) noexcept;
};
}
