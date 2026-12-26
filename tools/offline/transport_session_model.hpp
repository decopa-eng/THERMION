#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>

namespace thm::offline {
// Isolated design witness for NET-08/09/12/15 and BIND-57/58/59.
// Single serialized slot; caller-supplied synthetic link identity and time.
// No sockets, bytes, real authentication, application admission or I/O.
using Tick=std::uint64_t;
enum class Lane : std::uint8_t { http, mqtt, websocket };
enum class Result : std::uint8_t { refused, accepted, complete, consumed, retired, notified, notification_failed };
enum class Phase : std::uint8_t { idle, receiving, complete, consumed };
struct Token {
    Lane lane{};
    std::uint64_t link{},session{},operation{};
    constexpr bool operator==(Token const&) const noexcept=default;
};
class Session final {
    Lane const lane_;
    std::size_t const limit_;
    std::uint64_t link_{},session_{},last_session_{},last_operation_{};
    std::optional<Tick> last_time_{};
    Tick session_expiry_{},operation_expiry_{};
    bool terminal_{},connected_{};
    std::optional<Token> active_{};
    Phase phase_{Phase::idle};
    std::size_t received_{},expected_{};
    constexpr void retire_operation() noexcept {
        active_.reset();phase_=Phase::idle;received_=expected_=0;operation_expiry_=0;
    }
    constexpr void retire_session() noexcept {
        retire_operation();session_=0;session_expiry_=0;
    }
    constexpr bool observe(std::optional<Tick> now) noexcept {
        if(terminal_)return false;
        if(!now||(last_time_&&*now<*last_time_)){
            terminal_=true;connected_=false;retire_session();return false;
        }
        last_time_=now;
        if(session_&&*now>=session_expiry_)retire_session();
        if(active_&&*now>=operation_expiry_)retire_operation();
        return true;
    }
    constexpr bool owns(Token token) const noexcept {
        return active_&&*active_==token;
    }
public:
    explicit constexpr Session(Lane lane,std::size_t limit) noexcept:lane_(lane),limit_(limit){
        terminal_=!limit||(lane!=Lane::http&&lane!=Lane::mqtt&&lane!=Lane::websocket);
    }
    Session(Session const&)=delete;
    Session& operator=(Session const&)=delete;
    [[nodiscard]] constexpr bool terminal() const noexcept{return terminal_;}
    [[nodiscard]] constexpr Phase phase() const noexcept{return phase_;}
    [[nodiscard]] constexpr std::size_t received() const noexcept{return received_;}
    [[nodiscard]] constexpr Result link(std::uint64_t generation,bool connected,std::optional<Tick> now) noexcept {
        if(!observe(now)||!generation||generation<link_)return Result::refused;
        if(generation==link_){
            if(connected&&!connected_)return Result::refused; // no revival of retired generation
            if(!connected){connected_=false;retire_session();}
            return Result::accepted;
        }
        retire_session();link_=generation;connected_=connected;
        return Result::accepted;
    }
    [[nodiscard]] constexpr Result begin(std::uint64_t generation,std::uint64_t session,Tick expiry,std::optional<Tick> now) noexcept {
        if(!observe(now)||!connected_||generation!=link_||session_||
           !session||session<=last_session_||expiry<=*now)return Result::refused;
        last_session_=session;session_=session;session_expiry_=expiry;last_operation_=0;
        return Result::accepted;
    }
    [[nodiscard]] constexpr Result start(Token token,std::size_t bytes,Tick expiry,std::optional<Tick> now) noexcept {
        if(!observe(now)||!session_||active_||token.lane!=lane_||token.link!=link_||token.session!=session_||
           !token.operation||token.operation<=last_operation_||!bytes||bytes>limit_||
           expiry<=*now||expiry>session_expiry_)return Result::refused;
        last_operation_=token.operation;active_=token;expected_=bytes;operation_expiry_=expiry;phase_=Phase::receiving;
        return Result::accepted;
    }
    // Only size/offset/completeness are modeled; upstream payload validation
    // remains a separate explicit input. No bytes or protocol parsing here.
    [[nodiscard]] constexpr Result fragment(Token token,std::size_t offset,std::size_t bytes,
                                            bool final,bool validated,std::optional<Tick> now) noexcept {
        if(!observe(now)||!owns(token)||phase_!=Phase::receiving)return Result::refused;
        if(offset!=received_||!bytes||bytes>expected_-received_||
           final!=(bytes==expected_-received_)||(final&&!validated)||(!final&&validated)){
            retire_operation();return Result::retired;
        }
        received_+=bytes;
        if(final){phase_=Phase::complete;return Result::complete;}
        return Result::accepted;
    }
    [[nodiscard]] constexpr Result consume(Token token,std::optional<Tick> now) noexcept {
        if(!observe(now)||!owns(token)||phase_!=Phase::complete)return Result::refused;
        phase_=Phase::consumed;return Result::consumed;
    }
    // Notification success/failure is not consumption, application acceptance
    // or a retry permission. Either outcome retires a consumed handle.
    [[nodiscard]] constexpr Result notify(Token token,bool notification_ok,std::optional<Tick> now) noexcept {
        if(!observe(now)||!owns(token)||phase_!=Phase::consumed)return Result::refused;
        retire_operation();return notification_ok?Result::notified:Result::notification_failed;
    }
    [[nodiscard]] constexpr Result cancel(Token token,std::optional<Tick> now) noexcept {
        if(!observe(now)||!owns(token))return Result::refused;
        retire_operation();return Result::retired;
    }
    [[nodiscard]] constexpr Result end(std::uint64_t generation,std::uint64_t session,std::optional<Tick> now) noexcept {
        if(!observe(now)||!session_||generation!=link_||session!=session_)return Result::refused;
        retire_session();return Result::retired;
    }
};
}
