#pragma once
#include "lan_tls_trust.hpp"
#include "blob_checkpoint.hpp"
#include "nvs_wifi_profile.hpp"
#include "platform_clock.hpp"
#if defined(ESP_PLATFORM) || defined(THERMION_TEST_NVS)
#include <algorithm>
#include <sodium.h>
namespace thm::qualification {
// Public local trust configuration only. No credentials, live session,
// CA private key or restored operation grant. The externally anchored
// digest covers the entire canonical record, including disabled state.
struct PrinterTrustProfile {
    std::uint64_t domain{},generation{};
    candidate::WifiProfileRecord wifi{};
    LanTlsEndpoint endpoint{};
    candidate::ReadOnlyQuery query{};
    std::array<char,64> name{};
    std::array<unsigned char,32> ca_sha256{};
    bool enabled{};
    constexpr bool operator==(PrinterTrustProfile const&) const noexcept=default;
};
using PrinterTrustBytes=std::array<std::uint8_t,164>;
[[nodiscard]] inline bool valid_printer_trust(PrinterTrustProfile const& r) noexcept {
    if(!r.domain)return false;
    if(!r.enabled)return r.wifi==candidate::WifiProfileRecord{}&&r.endpoint==LanTlsEndpoint{}&&
        r.query==candidate::ReadOnlyQuery{}&&r.name==std::array<char,64>{}&&
        r.ca_sha256==std::array<unsigned char,32>{};
    if(!r.generation||!r.wifi.generation||!r.wifi.profile||!valid_lan_endpoint(r.endpoint)||
       candidate::read_only_query_path(r.query).empty()||r.name.back()||
       !valid_tls_name(r.name.data())||r.ca_sha256==std::array<unsigned char,32>{})return false;
    const auto end=std::find(r.name.begin(),r.name.end(),'\0');
    return std::all_of(end,r.name.end(),[](char c){return c==0;});
}
// Explicit big-endian integers; no ABI padding or bool representation on disk.
[[nodiscard]] inline PrinterTrustBytes encode_printer_trust(PrinterTrustProfile const& r) noexcept {
    PrinterTrustBytes b{'T','H','M','P','T','R','1',0};
    std::size_t pos=8;
    auto put=[&](std::uint64_t v,unsigned n) noexcept {
        for(unsigned i=n;i>0;--i)b[pos++]=static_cast<std::uint8_t>(v>>((i-1)*8));
    };
    put(r.domain,8);put(r.generation,8);put(r.wifi.generation,8);put(r.wifi.profile,8);
    put(r.endpoint.peer,4);put(r.endpoint.source,4);put(r.endpoint.port,2);
    for(char ch:r.endpoint.interface)b[pos++]=static_cast<std::uint8_t>(ch);
    put(static_cast<std::uint8_t>(r.query),1);
    for(char ch:r.name)b[pos++]=static_cast<std::uint8_t>(ch);
    for(auto byte:r.ca_sha256)b[pos++]=byte;
    put(r.enabled?1U:0U,1);return b;
}
[[nodiscard]] inline std::optional<PrinterTrustProfile> decode_printer_trust(PrinterTrustBytes const& b) noexcept {
    std::size_t pos=8;
    auto get=[&](unsigned n) noexcept {
        std::uint64_t v{};for(unsigned i=0;i<n;++i)v=(v<<8)|b[pos++];return v;
    };
    PrinterTrustProfile r;
    r.domain=get(8);r.generation=get(8);r.wifi={get(8),get(8)};
    r.endpoint.peer=static_cast<std::uint32_t>(get(4));
    r.endpoint.source=static_cast<std::uint32_t>(get(4));
    r.endpoint.port=static_cast<std::uint16_t>(get(2));
    for(char& ch:r.endpoint.interface)ch=static_cast<char>(b[pos++]);
    r.query=static_cast<candidate::ReadOnlyQuery>(get(1));
    for(char& ch:r.name)ch=static_cast<char>(b[pos++]);
    for(auto& byte:r.ca_sha256)byte=b[pos++];
    const auto enabled=get(1);r.enabled=enabled==1;
    if(enabled>1||!valid_printer_trust(r)||encode_printer_trust(r)!=b)return {};
    return r;
}
[[nodiscard]] inline std::optional<CheckpointAnchor> printer_trust_anchor(PrinterTrustProfile const& r) noexcept {
    if(!valid_printer_trust(r))return {};
    const auto bytes=encode_printer_trust(r);
    CheckpointAnchor a{r.generation,{}};
    if(crypto_hash_sha256(a.digest.data(),bytes.data(),bytes.size())!=0)return {};
    return a;
}
enum class PrinterTrustCommit : std::uint8_t { refused, committed, unknown };
// Existing exclusive initialized namespace only. The independent anchor
// must be dedicated to this exact deployment and record type and resist
// rollback; an ordinary second NVS key is NOT an independent anchor.
// Anchor first: interrupted advancement fails closed, never rolls back.
// No automatic initialization, repair, downgrade, or retry.
class NvsPrinterTrustStore final {
    struct Handle {
        nvs_handle_t value{};
        ~Handle(){if(value)nvs_close(value);}
        Handle() noexcept=default;
        Handle(Handle const&)=delete;
        Handle& operator=(Handle const&)=delete;
        [[nodiscard]] bool open(nvs_open_mode_t mode) noexcept {
            return nvs_open_from_partition("thm_local","printer_trust",mode,&value)==ESP_OK&&value;
        }
    };
    [[nodiscard]] static std::optional<PrinterTrustProfile> read(nvs_handle_t h) noexcept {
        PrinterTrustBytes bytes{};std::size_t size=bytes.size();
        if(!h||nvs_get_blob(h,"profile",bytes.data(),&size)!=ESP_OK||size!=bytes.size())return {};
        return decode_printer_trust(bytes);
    }
    [[nodiscard]] static bool configured(CheckpointAnchorPort a) noexcept{return a.context&&a.load&&a.advance;}
public:
    [[nodiscard]] static std::optional<PrinterTrustProfile> load(std::uint64_t domain,CheckpointAnchorPort a) noexcept {
        if(!domain||!configured(a))return {};
        const auto before=a.load(a.context);
        std::optional<PrinterTrustProfile> r;
        {
            Handle h;if(!before||!h.open(NVS_READONLY))return {};
            r=read(h.value);
        }
        if(!r||r->domain!=domain||printer_trust_anchor(*r)!=before||a.load(a.context)!=before)return {};
        return r;
    }
    [[nodiscard,gnu::noinline]] static PrinterTrustCommit replace(PrinterTrustProfile const& old_input,
        PrinterTrustProfile const& next_input,CheckpointAnchorPort a,candidate::NetworkTick duration,bool approval) noexcept {
        using R=PrinterTrustCommit;
        // Snapshot caller input before borrowed callbacks.
        const auto old=old_input,next=next_input;
        if(!approval||!configured(a)||!old.domain||old.domain!=next.domain||
           old.generation==std::numeric_limits<std::uint64_t>::max()||next.generation!=old.generation+1||
           !duration||duration>1000000)return R::refused;
        const auto before=printer_trust_anchor(old),after=printer_trust_anchor(next);
        const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,duration);
        if(!before||!after||!deadline)return R::refused;
        auto floor=*start;
        auto live=[&]() noexcept {
            const auto now=platform_monotonic_tick();
            if(!platform_within_deadline(now,floor,*deadline))return false;
            floor=*now;return true;
        };
        if(load(old.domain,a)!=old||!live())return R::refused;
        {
            Handle h;if(!h.open(NVS_READWRITE)||read(h.value)!=old||
               a.load(a.context)!=before||!live())return R::refused;
            // From this point any failed acknowledgement is uncertain:
            // the independent anchor may already have advanced.
            if(!a.advance(a.context,*before,*after)||!live()||a.load(a.context)!=after||
               read(h.value)!=old||!live())return R::unknown;
            const auto bytes=encode_printer_trust(next);
            if(nvs_set_blob(h.value,"profile",bytes.data(),bytes.size())!=ESP_OK||
               nvs_commit(h.value)!=ESP_OK||read(h.value)!=next||!live())return R::unknown;
        }
        return load(next.domain,a)==next&&live()?R::committed:R::unknown;
    }
};
// One live grant per stable owner lifetime; explicit next-operation renewal
// only after the previous authenticated payload is taken. The independently committed
// Wi-Fi profile is re-read on issuance. Later checks consult the independent
// anchor, not the NVS blob on every TLS record. The storage contract requires
// all authorized profile transitions to advance that anchor first; root
// network retirement remains responsible for link/association changes.
// All callers serialized; no provider reentry, no borrowed port after owner
// destruction. A reboot never restores a live grant or its monotonic deadline.
class NvsPrinterTrustAuthority final {
    const std::uint64_t domain_;
    const CheckpointAnchorPort anchor_;
    CheckpointAnchor expected_{};
    std::optional<LanTlsTrustOwner> grant_{std::in_place};
    candidate::SessionToken previous_{};
    bool attempted_{},issued_{},busy_{},finished_{},terminal_{},run_complete_{};
    [[nodiscard]] bool current() noexcept {
        if(terminal_||!issued_||grant_->retired()||!anchor_.context||!anchor_.load)return false;
        if(anchor_.load(anchor_.context)!=expected_){terminal_=true;grant_->revoke();return false;}
        return true;
    }
    struct Busy {bool& value;explicit Busy(bool& v) noexcept:value(v){v=true;}~Busy(){value=false;}};
public:
    NvsPrinterTrustAuthority(std::uint64_t domain,CheckpointAnchorPort anchor) noexcept:domain_(domain),anchor_(anchor){}
    NvsPrinterTrustAuthority(NvsPrinterTrustAuthority const&)=delete;
    NvsPrinterTrustAuthority& operator=(NvsPrinterTrustAuthority const&)=delete;
private:
    // Both entry points hold Busy. Re-read the canonical NVS record and
    // selected Wi-Fi only once per new grant; no storage writes.
    [[nodiscard,gnu::noinline]] bool issue_raw(candidate::SessionToken token,
        candidate::NetworkTick duration,bool renewal) noexcept {
        const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,duration);
        if(!deadline)return false;
        const auto r=NvsPrinterTrustStore::load(domain_,anchor_);
        if(!r||!r->enabled||NvsWifiProfileBackend::read_existing()!=r->wifi)return false;
        const auto expected=printer_trust_anchor(*r);
        if(!expected||(renewal&&*expected!=expected_)||anchor_.load(anchor_.context)!=expected)return false;
        const auto now=platform_monotonic_tick();
        if(!platform_within_deadline(now,*start,*deadline))return false;
        grant_.emplace();
        if(!grant_->provision(r->endpoint,token,r->query,r->name.data(),r->ca_sha256,*now,*deadline,true))return false;
        expected_=*expected;previous_=token;issued_=true;finished_=false;return true;
    }
public:
    [[nodiscard]] bool issue(candidate::SessionToken token,candidate::NetworkTick duration,bool approval) noexcept {
        if(busy_||attempted_||terminal_||!approval||!duration||duration>5000000)return false;
        Busy guard(busy_);attempted_=true;
        if(issue_raw(token,duration,false))return true;
        terminal_=true;return false;
    }
    // A serialized root caller may request precisely the next operation
    // after successful authenticated take, with renewed local approval. This is not
    // automatic retry or a replacement session. Failed/abandoned root
    // transports must not call renew; the root remains fail-closed.
    [[nodiscard]] bool renew(candidate::SessionToken token,candidate::NetworkTick duration,bool approval) noexcept {
        if(busy_||terminal_||run_complete_||!issued_||!finished_||!grant_->retired()||!approval||
           !duration||duration>5000000||token.lane!=previous_.lane||
           token.network!=previous_.network||token.session!=previous_.session||
           previous_.operation==std::numeric_limits<std::uint64_t>::max()||
           token.operation!=previous_.operation+1)return false;
        Busy guard(busy_);finished_=false;
        if(issue_raw(token,duration,true))return true;
        terminal_=true;grant_->revoke();return false;
    }
    // Root calls only after successful parsed delivery and normal run end.
    // This cannot be used to renew within the completed run.
    [[nodiscard]] bool complete_run() noexcept {
        if(busy_||terminal_||run_complete_||!issued_||!finished_||!grant_->retired())return false;
        run_complete_=true;return true;
    }
    [[nodiscard]] bool restart(candidate::SessionToken token,candidate::NetworkTick duration,bool approval) noexcept {
        if(busy_||terminal_||!run_complete_||!approval||!duration||duration>5000000||
           token.lane!=previous_.lane||token.network!=previous_.network||
           token.session<=previous_.session||token.operation!=1)return false;
        Busy guard(busy_);run_complete_=false;finished_=false;
        // A new approved run still requires the exact anchored profile.
        if(issue_raw(token,duration,true))return true;
        terminal_=true;grant_->revoke();return false;
    }
    void revoke() noexcept {if(!busy_){attempted_=terminal_=true;finished_=run_complete_=false;grant_->revoke();}}
    [[nodiscard]] LanTlsTrustPort port() & noexcept {
        return {this,
            [](void* p,LanTlsAdmission const& r,candidate::NetworkTick now) noexcept {
                auto& self=*static_cast<NvsPrinterTrustAuthority*>(p);
                if(self.busy_)return false;
                Busy guard(self.busy_);
                if(!self.current())return false;
                auto port=self.grant_->port();return port.check(port.context,r,now);
            },
            [](void* p,LanTlsAdmission const& r,candidate::NetworkTick now) noexcept {
                auto& self=*static_cast<NvsPrinterTrustAuthority*>(p);
                if(self.busy_)return false;
                Busy guard(self.busy_);
                if(!self.current())return false;
                auto port=self.grant_->port();return port.claim(port.context,r,now);
            },
            [](void* p,LanTlsAdmission const& r,bool delivered) noexcept {
                auto& self=*static_cast<NvsPrinterTrustAuthority*>(p);
                if(self.busy_)return;
                Busy guard(self.busy_);
                // Release without a new borrowed anchor callback after
                // final authenticated take. Renewal rechecks the anchor.
                if(self.terminal_||!self.issued_||self.grant_->retired())return;
                auto port=self.grant_->port();port.finish(port.context,r,delivered);
                if(self.grant_->retired()){
                    self.finished_=delivered;
                    if(!delivered)self.terminal_=true;
                }
            }};
    }
    LanTlsTrustPort port() &&=delete;
};
}
#endif
