#include "web_asset.hpp"
#include "web_lifecycle.hpp"
#include "web_transport.hpp"
#include "web_wire.hpp"
#include "web_provider.hpp"
#include <array>
#include <cstdint>
namespace {
volatile std::uint32_t fixture_sink{};
#if THM_WEB_RETAIN == 5
// Fake raw provider only: no socket, hardware, authorization or SDK calls.
bool raw_guard(void*,thm::WebTransferScope scope) noexcept {
    return scope==thm::WebTransferScope{1,1};
}
thm::WebRawWrite raw_send(void*,thm::WebTransferScope,std::span<std::byte const> bytes) noexcept {
    std::uint32_t checksum=0;
    for(auto b:bytes)checksum=checksum*33U+std::to_integer<unsigned char>(b);
    fixture_sink=checksum;
    return {thm::WebRawOutcome::accepted,bytes.size()};
}
thm::WebProviderRelease raw_release(void*,thm::WebTransferScope,thm::WebClose) noexcept {
    return thm::WebProviderRelease::confirmed;
}
#elif THM_WEB_RETAIN >= 3
// Deliberately fake provider, no network or device API. Link witness only.
thm::WebIo headers(void*,thm::WebTransferScope,thm::WebPreviewPlan const& plan) noexcept {
#if THM_WEB_RETAIN == 4
    std::array<char,thm::web_wire_header_limit> buffer{};
    auto const count=thm::write_web_preview_header(plan,buffer);
    if(!count)return thm::WebIo::failed;
    // Observe the entire bounded output without any network or device API.
    std::uint32_t checksum=0;
    for(std::size_t i=0;i<count;++i)
        checksum=checksum*33U+static_cast<unsigned char>(buffer[i]);
    fixture_sink=checksum;
    return thm::WebIo::committed;
#else
    return plan.status()==200?thm::WebIo::committed:thm::WebIo::failed;
#endif
}
thm::WebBodyWrite body(void*,thm::WebTransferScope,std::span<std::uint8_t const> bytes) noexcept {
    return {thm::WebIo::committed,bytes.size()};
}
bool close(void*,thm::WebTransferScope,thm::WebClose) noexcept {return true;}
#endif
}
extern "C" void app_main(){
    // Retention witness only. Never run or flash this link experiment.
#if THM_WEB_RETAIN >= 3
    using namespace thm;
    constexpr auto admission=WebAdmission::admitted;
    auto const plan=plan_web_preview({admission,WebMethod::get,WebRoute::preview,true,"gzip"});
    WebTransferObservation const observation{{1,1},0,admission};
#if THM_WEB_RETAIN == 5
    WebPreviewProvider provider({nullptr,raw_guard,raw_send,raw_release},observation.scope);
    WebPreviewTransport transport(provider.bind(),plan,observation,{100,10});
#else
    WebPreviewTransport transport({nullptr,headers,body,close},plan,observation,{100,10});
#endif
    auto const first=transport.step(observation);
    auto const second=transport.step(observation);
    transport.cancel(observation.scope);
    fixture_sink=static_cast<std::uint32_t>(transport.acknowledged())+
        static_cast<std::uint32_t>(transport.end())+static_cast<std::uint32_t>(transport.cleanup())+
        static_cast<std::uint32_t>(first)+static_cast<std::uint32_t>(second);
#elif THM_WEB_RETAIN == 2
    using namespace thm;
    constexpr auto admission=WebAdmission::admitted;
    auto const plan=plan_web_preview({admission,WebMethod::get,WebRoute::preview,true,"gzip"});
    WebTransferObservation const observation{{1,1},0,admission};
    WebPreviewLifecycle lifecycle(plan,WebHeaderCommit::confirmed,observation,{100,10});
    auto const offered=lifecycle.offer(observation,512);
    bool const written=lifecycle.acknowledge(observation,offered.offer.ticket,offered.offer.bytes.size());
    bool const active=lifecycle.poll(observation);
    lifecycle.cancel(observation.scope);
    fixture_sink=static_cast<std::uint32_t>(lifecycle.acknowledged())+
        static_cast<std::uint32_t>(lifecycle.end())+static_cast<std::uint32_t>(written)+
        static_cast<std::uint32_t>(active);
#elif THM_WEB_RETAIN == 1
    auto const response=thm::select_web_asset(true,"gzip");
    auto const chunk=thm::web_asset_chunk(response,0,512);
    fixture_sink=chunk.empty()?0U:static_cast<std::uint32_t>(chunk.front())+
        static_cast<std::uint32_t>(response.body.size());
#else
    fixture_sink=0U;
#endif
}
