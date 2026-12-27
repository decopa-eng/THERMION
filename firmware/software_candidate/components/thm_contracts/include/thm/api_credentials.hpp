#pragma once
#include "thm/native_api_contract.hpp"
namespace thm::candidate {
using AuthKey=std::array<std::uint8_t,32>;
using AuthEpoch=std::array<std::uint8_t,32>;
using AuthSignature=std::array<std::uint8_t,64>;
struct ApiCredential {
    std::uint64_t generation{};
    AuthKey key{};
    AuthEpoch epoch{};
    NetworkIdentity network{};
    TransportLane lane{};
    std::uint64_t session{};
    NetworkTick expiry{};
    bool status{},stop{};
    constexpr bool operator==(ApiCredential const&) const noexcept=default;
};
struct CredentialPort {
    void const* context{};
    std::optional<ApiCredential> (*read)(void const*) noexcept{};
    [[nodiscard]] std::optional<ApiCredential> current() const noexcept{return context&&read?read(context):std::nullopt;}
};
struct SignedApiProof {
    std::uint64_t generation{};
    AuthEpoch epoch{};
    ApiRequest request{};
    AuthSignature signature{};
};
using AuthBytes=std::array<std::uint8_t,106>;
[[nodiscard]] constexpr AuthBytes encode_auth(SignedApiProof const& p) noexcept {
    AuthBytes out{};std::size_t i{};
    constexpr std::array<std::uint8_t,16> domain{'T','H','E','R','M','I','O','N','-','A','P','I','-','V','1',0};
    auto bytes=[&](auto const& a){for(auto b:a)out[i++]=b;};
    auto u64=[&](std::uint64_t v){for(unsigned shift=64;shift;){shift-=8;out[i++]=static_cast<std::uint8_t>(v>>shift);}};
    bytes(domain);u64(p.generation);bytes(p.epoch);
    auto const& r=p.request;out[i++]=static_cast<std::uint8_t>(r.token.lane);out[i++]=static_cast<std::uint8_t>(r.operation);
    u64(r.token.network.link);u64(r.token.network.address);u64(r.token.session);u64(r.token.operation);u64(r.mode_generation);u64(r.expiry);
    return out;
}
struct ApiProofSource {
    void* context{};
    std::optional<SignedApiProof> (*read)(void*,ApiRequest const&) noexcept{};
};
[[nodiscard]] constexpr bool nonzero_auth_bytes(AuthKey const& a) noexcept{for(auto b:a)if(b)return true;return false;}
}
