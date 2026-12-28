#include "sdk_local_tls.hpp"
#include "candidate_application.hpp"
#include "mbedtls/x509.h"
#include "thm/http_response_reader.hpp"
#include "thm/prusalink_observation.hpp"
#include "thm/moonraker_observation.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
namespace {
using namespace thm::qualification;
using namespace thm::candidate;
constexpr NetworkIdentity identity{1,1};
struct Witness {bool network{true},time{true};};
// Explicit software-only Wi-Fi transaction witness. No radio, actual
// NVS provisioning or physical authority. Root must still commit it.
struct RootNetwork {
    WifiProfileRecord record{1,10};
    std::optional<WifiSetupRequest> staged{};
    std::optional<WifiTrialEvidence> evidence{};
    NetworkIdentity id{1,1};
    bool available{true};
    CandidateWifiSetup ports() noexcept {
        return {{this,
            [](void* p) noexcept -> std::optional<WifiProfileRecord>{return static_cast<RootNetwork*>(p)->record;},
            [](void* p,WifiSetupRequest const& r) noexcept {
                static_cast<RootNetwork*>(p)->staged=r;return true;
            },
            [](void* p) noexcept {return static_cast<RootNetwork*>(p)->evidence;},
            [](void* p,WifiSetupRequest const& r,WifiProfileRecord old,WifiProfileRecord next) noexcept {
                auto& f=*static_cast<RootNetwork*>(p);
                if(f.staged!=r||f.record!=old)return false;
                f.record=next;f.staged.reset();return true;
            },
            [](void* p,WifiSetupRequest const&) noexcept {
                static_cast<RootNetwork*>(p)->staged.reset();return true;
            }},
            {this,[](void* p,WifiSetupAction action,WifiSetupRequest const& r,NetworkTick now) noexcept {
                auto& f=*static_cast<RootNetwork*>(p);
                if(action==WifiSetupAction::commit){f.id={2,1};f.evidence=WifiTrialEvidence{r,f.id,now};}
                return true;
            }},
            {this,[](void* p,std::optional<NetworkTick> now) noexcept -> std::optional<NetworkStatus>{
                auto& f=*static_cast<RootNetwork*>(p);
                if(!now||!f.available)return {};
                return NetworkStatus{LinkPhase::addressed,f.id,*now,*now};
            }},10000000};
    }
};
struct RootPreferences {
    thm::MockConfigRecord record{thm::mock_config_schema,1,{true,1}};
    unsigned writes{};
    CandidateLocalStorage ports() noexcept {
        return {{this,[](void* p) noexcept -> thm::ConfigRead{
            return {thm::ConfigReadStatus::record,static_cast<RootPreferences*>(p)->record};
        },[](void* p,thm::MockConfigRecord const& before,thm::MockConfigRecord const& after) noexcept {
            auto& f=*static_cast<RootPreferences*>(p);
            if(f.record!=before)return thm::ConfigCommit::not_committed;
            f.record=after;++f.writes;return thm::ConfigCommit::committed;
        }},{},0};
    }
};
[[noreturn]] void fail(char const* reason){
    std::fprintf(stderr,"THERMION_TLS_FAIL %s\n",reason);
    std::exit(1);
}
}
extern "C" void app_main(){
    using P=SdkTlsProgress;
    auto* ca_path=std::getenv("THM_TLS_CA");
    auto* port_text=std::getenv("THM_TLS_PORT");
    auto* mode=std::getenv("THM_TLS_CASE");
    if(!ca_path||!port_text||!mode)fail("missing fixture");
    char* end{};
    const auto port=std::strtoul(port_text,&end,10);
    if(!port||port>65535||!end||*end)fail("port");
    std::array<unsigned char,4096> ca{};
    auto* file=std::fopen(ca_path,"rb");
    if(!file)fail("CA file");
    const auto size=std::fread(ca.data(),1,ca.size(),file);
    const bool valid=size&&std::feof(file)&&!std::ferror(file);
    std::fclose(file);
    if(!valid)fail("CA size");
    Witness w;
    NetworkStatusPort network{&w,[](void* context,std::optional<NetworkTick> now) noexcept -> std::optional<NetworkStatus>{
        if(!now||!static_cast<Witness*>(context)->network)return {};
        return NetworkStatus{LinkPhase::addressed,identity,*now,*now};
    }};
    TlsWallTimePort wall{&w,[](void* context) noexcept -> std::optional<std::time_t>{
        if(!static_cast<Witness*>(context)->time)return {};
        return std::time(nullptr);
    }};
    const bool moon=std::strcmp(mode,"moon")==0;
    const bool query=std::strcmp(mode,"query")==0||moon;
    const bool abrupt=std::strcmp(mode,"abrupt")==0;
    const bool trailing=std::strcmp(mode,"trailing")==0;
    const bool good=std::strcmp(mode,"valid")==0;
    const bool transport=good||query||abrupt||trailing;
    const bool wrong_name=std::strcmp(mode,"name")==0;
    std::uint32_t required=0;
    if(wrong_name)required=MBEDTLS_X509_BADCERT_CN_MISMATCH;
    else if(std::strcmp(mode,"ca")==0)required=MBEDTLS_X509_BADCERT_NOT_TRUSTED;
    else if(std::strcmp(mode,"expired")==0)required=MBEDTLS_X509_BADCERT_EXPIRED;
    else if(!transport)fail("unknown case");
    if(good){
        w.time=false;
        SdkLocalTls unavailable(network,wall);
        if(unavailable.begin(static_cast<std::uint16_t>(port),"thermion.test",{ca.data(),size},identity,1000000,true)||
           unavailable.step()!=P::refused)fail("missing wall time");
        w.time=true;
    }
    constexpr SessionToken token{TransportLane::http,identity,1,1};
    const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,1000000);
    if(!deadline)fail("clock");
    const auto selected=moon||trailing?ReadOnlyQuery::moonraker_status:ReadOnlyQuery::prusalink_status;
    if(query){
        using Q=PrinterHttpProgress;
        const pa::AdvisoryConfig cfg{{moon?pa::PrinterProvider::klipper:pa::PrinterProvider::prusa,11,22},
                                     true,true,false,1000000,0,0};
        const auto p=static_cast<std::uint16_t>(port);
        constexpr NetworkIdentity admitted{2,1};
        constexpr SessionToken root_token{TransportLane::http,admitted,1,1};
        {
            RootNetwork f;auto ports=f.ports();
            CandidateApplication canceled({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},
                                          10000000,1,{}, {},ports);
            if(canceled.begin_wifi_setup(1,1,20,5000000,true)!=WifiSetupResult::testing||
               canceled.confirm_wifi_setup(1,true)!=WifiSetupResult::committed||
               !canceled.select_printer(ports.network,cfg)||
               !canceled.begin_local_printer_tls(p,"thermion.test",{ca.data(),size},wall,root_token,1000000,true))
                fail("root STOP fixture");
            if(canceled.local_stop()!=thm::LocalStopStatus::delivered_mock||
               canceled.step_printer_http()!=Q::refused||canceled.printer_view().network||
               canceled.begin_local_printer_tls(p,"thermion.test",{ca.data(),size},wall,root_token,1000000,true))
                fail("root STOP retirement");
        }
        RootNetwork f;auto ports=f.ports();RootPreferences prefs;
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,prefs.ports(),{},ports);
        if(app.select_printer(ports.network,cfg)||
           app.begin_wifi_setup(1,1,20,5000000,true)!=WifiSetupResult::testing||
           app.select_printer(ports.network,cfg)||
           app.confirm_wifi_setup(1,true)!=WifiSetupResult::committed||
           !app.select_printer(ports.network,cfg)||
           app.begin_local_printer_tls(p,"thermion.test",{ca.data(),size},wall,root_token,1000000,false)||
           !app.begin_local_printer_tls(p,"thermion.test",{ca.data(),size},wall,root_token,1000000,true))
            fail("root admitted TLS begin");
        const auto initial=app.local_dashboard();
        if(!initial.enabled||initial.wifi!=WifiConnectionState::admitted||
           initial.printer.activity||initial.printer.progress_permille||
           app.begin_local_printer_http(p,root_token,1000000,true)||
           app.begin_local_printer_tls(p,"thermion.test",{ca.data(),size},wall,root_token,1000000,true)||
           app.submit_printer(root_token,std::span<const std::uint8_t>{},1000000))
            fail("root pending operation isolation");
        auto progress=Q::pending;
        for(unsigned i=0;i<2000&&progress==Q::pending;++i){
            progress=app.step_printer_http();
            if(progress==Q::pending){timespec delay{0,1000000};(void)nanosleep(&delay,nullptr);}
        }
        const auto view=app.printer_view();
        const auto display=app.local_dashboard();
        if(progress!=Q::delivered||view.network!=admitted||!view.observation.activity||
           view.observation.activity->value!=pa::PrinterActivity::printing||
           !view.observation.progress_permille||view.observation.progress_permille->value!=500||
           view.observation.chamber_milli_c||view.revisions.activity!=1||view.revisions.progress!=1||
           !display.enabled||display.wifi!=WifiConnectionState::admitted||
           display.printer.provider!=cfg.source.provider||
           display.printer.activity!=pa::PrinterActivity::printing||display.printer.progress_permille!=500||
           display.history.heater_applied()||display.history.fan_rotation()||
           app.thermal().heater.applied()||app.thermal().fan.applied()||!app.mode().stop_asserted()||
           prefs.writes||app.step_printer_http()!=Q::refused)
            fail("root advisory delivery");
        f.available=false;
        const auto lost=app.local_dashboard();
        if(lost.wifi!=WifiConnectionState::retired||lost.printer.provider||lost.printer.activity||
           lost.printer.progress_permille||app.printer_view().network||
           app.wifi_setup_state()!=WifiSetupResult::committed)fail("root lost network");
        f.available=true;
        if(app.local_dashboard().wifi!=WifiConnectionState::retired||app.wifi_network_port().context)
            fail("root sticky retirement");
        app.close();
        if(app.local_dashboard().enabled||app.step_printer_http()!=Q::refused)fail("root terminal close");
        std::printf("THERMION_TLS_ADVISORY %s PASS\n",moon?"moonraker":"prusalink");
        std::printf("THERMION_TLS_PRINTER_OWNER %s PASS\n",moon?"moonraker":"prusalink");
        std::printf("THERMION_TLS_APPLICATION_ROOT %s PASS\n",moon?"moonraker":"prusalink");
        std::printf("THERMION_TLS_RUNTIME_CASE %s flags=0 PASS\n",mode);
        std::fflush(stdout);
        std::exit(0);
    }
    SdkLocalTls tls(network,wall);
    const bool combined=abrupt||trailing;
    if(combined){
        if(!tls.begin_status_until(static_cast<std::uint16_t>(port),"thermion.test",{ca.data(),size},
                                   selected,token,*start,*deadline,true))fail("combined begin");
    }else if(!tls.begin(static_cast<std::uint16_t>(port),wrong_name?"wrong.test":"thermion.test",
                  {ca.data(),size},identity,1000000,true))fail("begin");
    if(tls.begin_query(ReadOnlyQuery::prusalink_status,token)||tls.take_query())fail("unverified query");
    auto result=P::pending;
    // Owner deadline is authoritative; the outer bound only prevents a
    // broken test harness spinning forever if the owner fails to retire.
    for(unsigned i=0;!combined&&i<2000&&result==P::pending;++i){
        result=tls.step();
        if(result==P::pending){timespec delay{0,1000000};(void)nanosleep(&delay,nullptr);}
    }
    const auto flags=tls.certificate_failure_flags();
    if(transport){
        using Q=SdkTlsQueryProgress;
        if(good){
            if(result!=P::verified||flags)fail("valid handshake");
            auto wrong=token;wrong.network={2,1};
            if(tls.begin_query(selected,wrong)||tls.begin_query(static_cast<ReadOnlyQuery>(255),token)||
               !tls.begin_query(selected,token)||tls.begin_query(selected,token)||tls.take_query())fail("query admission");
            w.network=false;
            if(tls.step_query()!=Q::refused)fail("network loss before data");
        }else{
            auto progress=Q::pending;
            for(unsigned i=0;i<2000&&progress==Q::pending;++i){
                progress=tls.step_status();
                if(progress==Q::pending){timespec delay{0,1000000};(void)nanosleep(&delay,nullptr);}
            }
            SessionPayload response{};
            response.size=1;response.bytes[0]=0xa5;
            const bool taken=tls.take_query_into(response);
            if(progress!=Q::refused||taken||response.size!=1||response.bytes[0]!=0xa5)
                fail("invalid TLS response delivered or output modified");
            if(tls.take_query_into(response))fail("repeated direct take");
        }
    }else if(result!=P::refused||(flags&required)!=required){
        std::fprintf(stderr,"THERMION_TLS_CERT_EVIDENCE case=%s result=%u flags=%lu required=%lu\n",
                     mode,static_cast<unsigned>(result),static_cast<unsigned long>(flags),
                     static_cast<unsigned long>(required));
        fail("wrong certificate failure reason");
    }
    if(tls.step()!=P::refused||tls.step_query()!=SdkTlsQueryProgress::refused||tls.take_query()||
       tls.begin_query(ReadOnlyQuery::prusalink_status,token)||
       tls.begin(static_cast<std::uint16_t>(port),"thermion.test",{ca.data(),size},identity,1000000,true))
        fail("terminal retirement");
    tls.close();
    std::printf("THERMION_TLS_RUNTIME_CASE %s flags=%lu PASS\n",mode,static_cast<unsigned long>(flags));
    std::fflush(stdout);
    std::exit(0);
}
