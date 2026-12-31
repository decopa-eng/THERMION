#pragma once
// Native/SDK fixture observation only. Never included in a selected target
// translation unit or exposed as a production response/capability.
#include "selected_runtime.hpp"
#ifdef ESP_PLATFORM
#include "sdk_async_preview_entry.hpp"
#endif
namespace thm::qualification {
struct SelectedStatusObservation {
    SelectedStatusDelivery delivery{SelectedStatusDelivery::refused};
    unsigned calls{},code{403};
    SelectedStatus state{SelectedStatus::owner_invalid};
    std::size_t length{};
    std::string_view payload{},type{},cache{"no-store"},methods{};
    [[nodiscard]] static bool capture(void* context,SelectedStatusResponse const& response) noexcept {
        auto& observation=*static_cast<SelectedStatusObservation*>(context);
        ++observation.calls;
        observation.code=response.status();observation.state=response.projection();
        observation.length=response.content_length();observation.payload=response.body();
        observation.type=response.content_type();observation.cache=response.cache_control();
        observation.methods=response.allow();
        return true;
    }
    [[nodiscard]] SelectedStatusSink sink() noexcept{return {this,capture};}
    [[nodiscard]] unsigned status() const noexcept{return code;}
    [[nodiscard]] SelectedStatus projection() const noexcept{return state;}
    [[nodiscard]] std::size_t content_length() const noexcept{return length;}
    [[nodiscard]] std::string_view body() const noexcept{return payload;}
    [[nodiscard]] std::string_view content_type() const noexcept{return type;}
    [[nodiscard]] std::string_view cache_control() const noexcept{return cache;}
    [[nodiscard]] std::string_view allow() const noexcept{return methods;}
};
template<class Owner> [[nodiscard]] SelectedStatusObservation capture_status_api(
    SelectedRuntimeRoot& root,Owner& owner,bool local,WebMethod method,std::uint64_t id=0) noexcept {
    SelectedStatusObservation out{};
    out.delivery=root.local_status_api(owner,local,method,id,out.sink());
    return out;
}
template<class Owner> [[nodiscard]] SelectedStatusObservation capture_status_request(
    SelectedRuntimeRoot& root,Owner& owner,bool local,std::string_view wire,std::uint64_t id=0) noexcept {
    SelectedStatusObservation out{};
    out.delivery=root.local_status_request(owner,local,wire,id,out.sink());
    return out;
}
#ifdef ESP_PLATFORM
[[nodiscard]] inline SelectedStatusObservation capture_status_probe(
    SelectedRuntimeRoot& root,SdkNetworkOwnerLoop<SelectedRuntimeRoot>& owner,
    bool local,std::string_view wire,std::uint64_t id=0) noexcept {
    SelectedStatusObservation out{};
    out.delivery=thm_selected_status_request_probe(root,owner,local,wire,id,out.sink());
    return out;
}
#endif
}
