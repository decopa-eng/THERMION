#pragma once
#include "thm/update_request.hpp"
namespace thm::qualification {
// Scoped geometry of the two OTA slots and their metadata. This is not
// a complete partition-table authentication or permission to write.
// The expected geometry and nonzero layout ID must come from a trusted
// product policy, not from the same observation or image being checked.
struct OtaRegion {
    std::uint32_t address{},capacity{};
    bool encrypted{},readonly{};
    constexpr bool operator==(OtaRegion const&) const noexcept=default;
};
struct OtaGeometry {
    std::uint32_t flash_bytes{};
    OtaRegion a{},b{},metadata{};
    constexpr bool operator==(OtaGeometry const&) const noexcept=default;
};
// Diagnostic compatibility observation only. The borrowed port must
// inspect fresh platform evidence, never return a cached authorization.
// No write, flash lease, selection or maintenance authority.
struct OtaTargetInspectionPort {
    void* context{};
    bool (*inspect)(void*,candidate::VerifiedTransfer const&) noexcept{};
    [[nodiscard]] bool compatible(candidate::VerifiedTransfer const& transfer) const noexcept {
        return context&&inspect&&inspect(context,transfer);
    }
};
struct OtaLayoutPolicy {
    std::uint64_t id{};
    std::uint32_t reserved_end{};
    OtaGeometry expected{};
};
[[nodiscard]] constexpr bool matches_ota_layout(OtaLayoutPolicy const& policy,OtaGeometry const& observed) noexcept {
    constexpr std::uint32_t sector=0x1000,app_alignment=0x10000;
    if(!policy.id||!policy.reserved_end||policy.reserved_end%sector||
       !observed.flash_bytes||observed.flash_bytes%sector||observed!=policy.expected)return false;
    auto valid=[&](OtaRegion r,std::uint32_t alignment) constexpr noexcept {
        return r.address>=policy.reserved_end&&r.address%alignment==0&&r.capacity>=sector&&
            r.capacity%sector==0&&r.address<=observed.flash_bytes&&
            r.capacity<=observed.flash_bytes-r.address;
    };
    auto disjoint=[](OtaRegion a,OtaRegion b) constexpr noexcept {
        return std::uint64_t{a.address}+a.capacity<=b.address||
            std::uint64_t{b.address}+b.capacity<=a.address;
    };
    return valid(observed.a,app_alignment)&&valid(observed.b,app_alignment)&&
        valid(observed.metadata,sector)&&observed.metadata.capacity==2*sector&&
        disjoint(observed.a,observed.b)&&disjoint(observed.a,observed.metadata)&&
        disjoint(observed.b,observed.metadata);
}
[[nodiscard]] constexpr bool ota_image_fits(OtaLayoutPolicy const& policy,OtaGeometry const& observed,
    candidate::BootSlot running,candidate::CandidateImage const& image) noexcept {
    using namespace candidate;
    if(!matches_ota_layout(policy,observed)||!known_slot(running)||!known_slot(image.target)||
       image.target==running||image.layout!=policy.id||!image.bytes||!known_digest(image.digest))return false;
    const auto target=image.target==BootSlot::a?observed.a:observed.b;
    return !target.readonly&&!observed.metadata.readonly&&image.bytes<=target.capacity;
}
}
