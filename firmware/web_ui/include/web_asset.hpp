#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
namespace thm {
enum class WebAssetStatus : std::uint8_t { invalid, not_acceptable, available };
// Historical immutable asset only. No HTTP server, authentication or
// mutation authority. Caller supplies a combined bounded header value.
struct WebAssetResponse {
    WebAssetStatus status{WebAssetStatus::invalid};
    std::span<std::uint8_t const> body{};
    std::string_view content_type{},content_encoding{},cache_control{},vary{};
};
// Absent field differs from a present empty field. Gzip only, no stored
// identity fallback. Strict bounded grammar; malformed fields fail closed.
[[nodiscard]] WebAssetResponse select_web_asset(bool field_present,std::string_view accept_encoding) noexcept;
// Status-only negotiation avoids copying immutable metadata. The representation
// accessor is not authorization; the caller must first establish availability.
[[nodiscard]] WebAssetStatus select_web_asset_status(bool field_present,std::string_view accept_encoding) noexcept;
[[nodiscard]] WebAssetResponse const& web_asset_representation() noexcept;
// Borrow a bounded immutable range; no allocation, no whole-asset copy.
// Offset at end is an empty span; beyond end is rejected (empty).
[[nodiscard]] std::span<std::uint8_t const> web_asset_chunk(WebAssetResponse const& response,
    std::size_t offset,std::size_t requested) noexcept;
}
