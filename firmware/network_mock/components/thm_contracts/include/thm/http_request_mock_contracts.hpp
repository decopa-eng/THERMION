#pragma once
#include "thm/http_session_mock_contracts.hpp"
#include <array>
#include <cstddef>
namespace thm {
inline constexpr std::uint32_t http_request_mock_revision=1;
// Fixture capacity only; not a product network budget.
inline constexpr std::size_t mock_response_capacity=64;
enum class RequestPhase : std::uint8_t {
    idle, waiting_response, collecting, transport_complete, application_decided, retiring, faulted
};
enum class RequestResult : std::uint8_t { accepted, ignored, rejected, retired, unavailable };
enum class ApplicationVerdict : std::uint8_t { accepted, rejected };
struct RequestPolicy {
    Tick lifetime{};
    std::uint32_t maximum_requests{};
    std::size_t response_limit{};
};
struct RequestIdentity {
    HttpSessionIdentity session{};
    std::uint64_t request{};
    constexpr bool operator==(RequestIdentity const&) const noexcept=default;
};
struct ResponseCopy {
    RequestIdentity identity{};
    std::array<std::uint8_t,mock_response_capacity> bytes{};
    std::size_t size{};
};
struct RequestView {
    RequestPhase phase{RequestPhase::idle};
    std::optional<RequestIdentity> identity{};
    std::optional<Tick> deadline{};
    std::size_t received{};
    std::optional<std::size_t> declared_size{};
    bool cleanup_required{};
    bool transport_completed{};
    std::optional<ApplicationVerdict> application_verdict{};
    // No application mutation, durable commit or physical effect implied.
};
}
