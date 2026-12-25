#include "update_contracts.hpp"
#include <algorithm>

namespace thm::update_mock {
namespace {
constexpr bool known(ImageKind kind) noexcept {
    return kind==ImageKind::application||kind==ImageKind::full_image;
}
constexpr bool known(TargetIdentity const& t) noexcept {
    return t.board&&t.layout&&t.boot&&t.security;
}
}
Assessment assess(Request const& request,Context const& context,
                  Observation const& integrity,Observation const& authorization) noexcept {
    auto const& image=request.image;
    if(!request.generation||!known(image.kind)||!known(image.target)||!image.size||
       std::all_of(image.digest.begin(),image.digest.end(),[](auto b){return b==0;}))
        return Assessment::invalid_request;
    if(context.target_evidence!=Finding::verified||!known(context.target)||
       !known(context.expected_kind)||!context.capacity)
        return Assessment::unknown_context;
    if(image.kind!=context.expected_kind)return Assessment::incompatible_kind;
    if(image.target!=context.target)return Assessment::incompatible_target;
    if(image.size>context.capacity)return Assessment::exceeds_capacity;
    if(integrity.finding!=Finding::verified)return Assessment::integrity_unverified;
    if(integrity.bound!=request)return Assessment::integrity_mismatch;
    if(authorization.finding!=Finding::verified)return Assessment::authorization_unverified;
    if(authorization.bound!=request)return Assessment::authorization_mismatch;
    return Assessment::fixture_compatible;
}
}
