#pragma once
#include "thm/flash_lease.hpp"
#include <array>
namespace thm::candidate {
using ImageDigest=std::array<std::uint8_t,32>;
enum class BootSlot : std::uint8_t { a,b };
enum class BootValidation : std::uint8_t { pending,confirmed,rejected };
enum class BootSecurity : std::uint8_t { unknown,verified,failed };
struct BootIdentity {
    std::uint64_t generation{};
    BootSlot slot{};
    ImageDigest digest{};
    constexpr bool operator==(BootIdentity const&) const noexcept=default;
};
struct BootEvidence {
    BootIdentity running{};
    Tick observed_at{};
    BootValidation validation{};
    BootSecurity security{};
    bool rollback_eligible{};
    constexpr bool operator==(BootEvidence const&) const noexcept=default;
};
[[nodiscard]] constexpr bool known_digest(ImageDigest const& d) noexcept {
    for(auto byte:d)if(byte)return true;
    return false;
}
[[nodiscard]] constexpr bool known_slot(BootSlot s) noexcept{return s==BootSlot::a||s==BootSlot::b;}
struct BootEvidencePort {
    void* context{};
    std::optional<BootEvidence> (*read)(void*,std::optional<Tick>) noexcept{};
    [[nodiscard]] std::optional<BootEvidence> current(std::optional<Tick> now) const noexcept{
        return context&&read?read(context,now):std::nullopt;
    }
};
}
