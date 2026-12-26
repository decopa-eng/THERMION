#pragma once
// Original offline symbolic board-claim model. Not a board descriptor, GPIO map,
// hardware driver, electrical qualification, or source of product authority.
#include <cstddef>
#include <cstdint>
#include <span>

namespace thm::offline_board {
enum class Space : std::uint8_t { silicon, contact, net };
enum class Capability : std::uint8_t { input=1, indicator=2, console=4 };
enum class Phase : std::uint8_t { pre_app=1, reset=2, boot_debug=4, application=8 };
using Mask = std::uint8_t;
constexpr Mask all_phases=15;
constexpr Mask all_capabilities=7;
constexpr Mask bit(Phase p) noexcept { return static_cast<Mask>(p); }
constexpr Mask bit(Capability c) noexcept { return static_cast<Mask>(c); }
constexpr bool known(Space s) noexcept {
    return s==Space::silicon || s==Space::contact || s==Space::net;
}
constexpr bool valid_phases(Mask m) noexcept { return m!=0 && (m & ~all_phases)==0; }
constexpr bool valid_capabilities(Mask m) noexcept { return m!=0 && (m & ~all_capabilities)==0; }
constexpr bool one_capability(Capability c) noexcept {
    return c==Capability::input || c==Capability::indicator || c==Capability::console;
}
struct Identity { Space space; unsigned token; friend constexpr bool operator==(Identity,Identity)=default; };
struct Resource { unsigned canonical; Mask capabilities; Mask reserved; unsigned exclusive_group; };
struct Alias { Identity identity; unsigned canonical; };
struct Claim { Identity identity; unsigned owner; Capability capability; Mask phases; };
// Structural consistency is not permission; phase transitions and actual electrical state are outside this model.
enum class Result { consistent_fixture, invalid_descriptor, invalid_claim, unavailable, reserved, conflict };
constexpr Resource const* find(std::span<const Resource> resources,unsigned id) noexcept {
    for (auto const& r:resources) if(r.canonical==id) return &r;
    return nullptr;
}
constexpr Resource const* resolve(std::span<const Resource> resources,std::span<const Alias> aliases,Identity id) noexcept {
    for(auto const& a:aliases) if(a.identity==id) return find(resources,a.canonical);
    return nullptr;
}
constexpr Result validate(std::span<const Resource> resources,std::span<const Alias> aliases,std::span<const Claim> claims) noexcept {
    if(resources.empty()||aliases.empty()) return Result::invalid_descriptor;
    for(auto const& r:resources) {
        if(!r.canonical||!valid_capabilities(r.capabilities)||(r.reserved & ~all_phases)!=0) return Result::invalid_descriptor;
        unsigned count=0;
        for(auto const& other:resources) if(other.canonical==r.canonical) ++count;
        if(count!=1) return Result::invalid_descriptor;
        bool referenced=false;
        for(auto const& a:aliases) if(a.canonical==r.canonical) referenced=true;
        if(!referenced) return Result::invalid_descriptor;
    }
    for(auto const& a:aliases) {
        if(!known(a.identity.space)||!a.identity.token||!find(resources,a.canonical)) return Result::invalid_descriptor;
        unsigned count=0;
        for(auto const& other:aliases) if(other.identity==a.identity) ++count;
        if(count!=1) return Result::invalid_descriptor;
    }
    for(auto const& c:claims) {
        if(!known(c.identity.space)||!c.identity.token||!c.owner||!one_capability(c.capability)||!valid_phases(c.phases)) return Result::invalid_claim;
        auto const* r=resolve(resources,aliases,c.identity);
        if(!r||(r->capabilities & bit(c.capability))==0) return Result::unavailable;
        if((r->reserved & c.phases)!=0) return Result::reserved;
    }
    for(std::size_t i=0;i<claims.size();++i) {
        auto const* a=resolve(resources,aliases,claims[i].identity);
        for(std::size_t j=i+1;j<claims.size();++j) {
            auto const* b=resolve(resources,aliases,claims[j].identity);
            // No duplicate claim or implicit sharing even by the same owner.
            if((claims[i].phases & claims[j].phases)!=0 &&
               (a->canonical==b->canonical || (a->exclusive_group!=0 && a->exclusive_group==b->exclusive_group)))
                return Result::conflict;
        }
    }
    return Result::consistent_fixture;
}
} // namespace thm::offline_board
