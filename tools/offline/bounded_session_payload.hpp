#pragma once
#include "transport_session_model.hpp"
#include <array>
#include <span>

namespace thm::offline {
// Offline byte assembly witness; fixed storage, single serialized operation.
// Completion means structural assembly only, not protocol validation, trust,
// application admission or delivery. No borrowed view escapes the owner.
template<std::size_t Capacity>
class BoundedSessionPayload final {
    static_assert(Capacity>0);
    Session session_;
    std::array<std::uint8_t,Capacity> bytes_{};
    std::size_t size_{};
    constexpr void clear() noexcept {bytes_.fill(0);size_=0;}
    constexpr Result reconcile(Result result) noexcept {
        if(session_.phase()==Phase::idle)clear();
        return result;
    }
public:
    struct Payload {
        Token identity{};
        std::size_t size{};
        std::array<std::uint8_t,Capacity> bytes{};
    };
    explicit constexpr BoundedSessionPayload(Lane lane) noexcept:session_(lane,Capacity){}
    BoundedSessionPayload(BoundedSessionPayload const&)=delete;
    BoundedSessionPayload& operator=(BoundedSessionPayload const&)=delete;
    [[nodiscard]] constexpr Phase phase() const noexcept{return session_.phase();}
    [[nodiscard]] constexpr Result link(std::uint64_t generation,bool connected,std::optional<Tick> now) noexcept {
        return reconcile(session_.link(generation,connected,now));
    }
    [[nodiscard]] constexpr Result begin(std::uint64_t generation,std::uint64_t id,Tick expiry,std::optional<Tick> now) noexcept {
        return reconcile(session_.begin(generation,id,expiry,now));
    }
    [[nodiscard]] constexpr Result start(Token token,std::size_t size,Tick expiry,std::optional<Tick> now) noexcept {
        auto result=session_.start(token,size,expiry,now);
        if(result==Result::accepted)clear();
        return reconcile(result);
    }
    [[nodiscard]] constexpr Result fragment(Token token,std::size_t offset,std::span<std::uint8_t const> data,
                                            bool final,std::optional<Tick> now) noexcept {
        // The underlying metadata model's final validation flag is used only
        // for structurally complete assembly here, not semantic validation.
        auto result=session_.fragment(token,offset,data.size(),final,final,now);
        if(result==Result::accepted||result==Result::complete){
            for(std::size_t i=0;i<data.size();++i)bytes_[offset+i]=data[i];
            size_=session_.received();
        }
        return reconcile(result);
    }
    // Transfer a bounded value exactly once; receiver must separately validate
    // protocol/content. Internal staging is cleared, not a secure erase claim.
    [[nodiscard]] constexpr std::optional<Payload> take(Token token,std::optional<Tick> now) noexcept {
        if(reconcile(session_.consume(token,now))!=Result::consumed)return {};
        Payload result{token,size_,bytes_};clear();return result;
    }
    [[nodiscard]] constexpr Result notify(Token token,bool ok,std::optional<Tick> now) noexcept {
        return reconcile(session_.notify(token,ok,now));
    }
    [[nodiscard]] constexpr Result cancel(Token token,std::optional<Tick> now) noexcept {
        return reconcile(session_.cancel(token,now));
    }
    [[nodiscard]] constexpr Result end(std::uint64_t generation,std::uint64_t id,std::optional<Tick> now) noexcept {
        return reconcile(session_.end(generation,id,now));
    }
};
}
