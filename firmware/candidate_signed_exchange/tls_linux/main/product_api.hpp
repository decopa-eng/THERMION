#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include "selected_status.hpp"

namespace thm::qualification {
// PF-03's deliberately closed versioned HTTP fixture contract. No generic
// dispatch, query strings, credentials, body, mutation or selected listener.
// A boot ID is a synthetic per-fixture process identity, not a device ID.
inline constexpr std::size_t product_api_request_limit=192;
inline constexpr std::size_t product_api_boot_size=32;
// Linux gateway and SDK owner use the same OS CLOCK_MONOTONIC in us.
// A caller cannot extend the two-second connection budget in the private
// envelope. This is fixture admission only, not real network authority.
inline constexpr std::uint64_t product_api_deadline_budget_us=2'000'000;
[[nodiscard]] constexpr bool product_api_deadline_valid(
    std::optional<std::uint64_t> now,std::uint64_t deadline) noexcept {
    return now&&deadline>*now&&deadline-*now<=product_api_deadline_budget_us;
}
static_assert(!product_api_deadline_valid({},1));
static_assert(!product_api_deadline_valid(5,0));
static_assert(!product_api_deadline_valid(5,5));
static_assert(product_api_deadline_valid(5,6));
static_assert(product_api_deadline_valid(5,2'000'005));
static_assert(!product_api_deadline_valid(5,2'000'006));

// Request-local observation of the immutable private deadline. An invalid,
// backwards or elapsed reading retires this admission permanently, even if
// a subsequent reading would be within the original budget.
class ProductApiDeadline {
    std::uint64_t deadline_;
    std::optional<std::uint64_t> last_{};
    bool retired_{false};
public:
    explicit constexpr ProductApiDeadline(std::uint64_t deadline) noexcept:deadline_(deadline){}
    [[nodiscard]] constexpr bool observe(std::optional<std::uint64_t> now) noexcept {
        if(retired_||!product_api_deadline_valid(now,deadline_)||
           (last_&&now&&*now<*last_)){
            retired_=true;return false;
        }
        last_=now;return true;
    }
    [[nodiscard]] constexpr std::optional<std::uint64_t> last() const noexcept{return last_;}
};
static_assert([]{ProductApiDeadline d{100};return d.observe(5)&&d.observe(5)&&
    d.observe(6)&&!d.observe(5)&&!d.observe(7);}());
static_assert([]{ProductApiDeadline d{100};return d.observe(5)&&
    !d.observe({})&&!d.observe(6);}());
static_assert([]{ProductApiDeadline d{100};return d.observe(99)&&
    !d.observe(100)&&!d.observe(99);}());

enum class ProductApiRoute : std::uint8_t { capabilities,status };
struct ProductApiRequest {
    unsigned code{400};
    ProductApiRoute route{ProductApiRoute::capabilities};
    WebMethod method{WebMethod::invalid};
};
[[nodiscard]] constexpr bool product_api_boot_valid(std::string_view id) noexcept {
    if(id.size()!=product_api_boot_size)return false;
    for(const char c:id)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
    return true;
}
// Private fixture channel: bind each envelope to the current synthetic boot
// and its contiguous, bounded sequence. Reject replay/future/foreign boot
// without advancing the sequence; this is not public HTTP authentication.
class ProductApiReadSequence {
    std::uint64_t last_{};
public:
    [[nodiscard]] constexpr bool consume(std::string_view boot,
        std::string_view expected_boot,std::uint64_t sequence) noexcept {
        if(!product_api_boot_valid(boot)||boot!=expected_boot||
           last_>=64||sequence!=last_+1)return false;
        last_=sequence;
        return true;
    }
};
static_assert([]{
    constexpr std::string_view boot="0123456789abcdef0123456789abcdef";
    ProductApiReadSequence s;
    return !s.consume(boot,boot,0)&&!s.consume(boot,boot,2)&&
        !s.consume("ffffffffffffffffffffffffffffffff",boot,1)&&
        s.consume(boot,boot,1)&&!s.consume(boot,boot,1)&&
        !s.consume(boot,boot,3)&&s.consume(boot,boot,2);
}());
[[nodiscard]] constexpr ProductApiRequest product_api_request(
    std::string_view wire,std::string_view boot,bool read_admitted) noexcept {
    if(!read_admitted||!product_api_boot_valid(boot))return {403};
    if(wire.size()>product_api_request_limit)return {413};
    const auto space=wire.find(' ');
    if(space==wire.npos||space==0||space>16)return {};
    const auto method=wire.substr(0,space);
    // Reuse selected status's canonical method contract (including
    // unsupported uppercase methods); never broaden its original route.
    std::array<char,selected_status_request_limit> canonical{};
    constexpr std::string_view tail=" /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
    static_assert(16+tail.size()<=selected_status_request_limit);
    for(std::size_t i=0;i<space;++i)canonical[i]=method[i];
    for(std::size_t i=0;i<tail.size();++i)canonical[space+i]=tail[i];
    const auto parsed=selected_status_request_method({canonical.data(),space+tail.size()});
    if(parsed==WebMethod::invalid)return {};
    wire.remove_prefix(space+1);
    constexpr std::string_view capabilities=" /api/v1/capabilities HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
    constexpr std::string_view status=" /api/v1/status HTTP/1.1\r\nHost: thermion.local\r\nIf-Match: \"";
    constexpr std::string_view suffix="-config-unavailable\"\r\n\r\n";
    ProductApiRoute route=ProductApiRoute::capabilities;
    if(wire!=capabilities.substr(1)){
        if(!wire.starts_with(status.substr(1))||!wire.ends_with(suffix))return {};
        wire.remove_prefix(status.size()-1);wire.remove_suffix(suffix.size());
        if(!product_api_boot_valid(wire))return {};
        if(wire!=boot)return {412};
        route=ProductApiRoute::status;
    }
    if(parsed==WebMethod::unsupported)return {405};
    return {200,route,parsed};
}
}
