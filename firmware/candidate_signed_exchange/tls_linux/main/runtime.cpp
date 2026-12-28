#include "sdk_local_tls.hpp"
#include "candidate_printer.hpp"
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
        {
            CandidatePrinter canceled;
            if(!canceled.select(network,cfg)||
               !canceled.begin_tls_local(p,"thermion.test",{ca.data(),size},wall,token,1000000))
                fail("printer cancel fixture");
            canceled.cancel_http();
            if(canceled.step_http()!=Q::refused||canceled.view().network||
               canceled.begin_tls_local(p,"thermion.test",{ca.data(),size},wall,token,1000000))
                fail("printer terminal cancellation");
        }
        CandidatePrinter printer;
        if(!printer.select(network,cfg)||
           !printer.begin_tls_local(p,"thermion.test",{ca.data(),size},wall,token,1000000))
            fail("printer TLS begin");
        const auto initial=printer.view();
        if(initial.network!=identity||
           (initial.observation.activity&&initial.observation.activity->value)||
           (initial.observation.progress_permille&&initial.observation.progress_permille->value)||
           printer.begin_http_local(p,token,1000000)||
           printer.begin_tls_local(p,"thermion.test",{ca.data(),size},wall,token,1000000)||
           printer.submit(token,std::span<const std::uint8_t>{},1000000))
            fail("printer pending operation isolation");
        auto progress=Q::pending;
        for(unsigned i=0;i<2000&&progress==Q::pending;++i){
            progress=printer.step_http();
            if(progress==Q::pending){timespec delay{0,1000000};(void)nanosleep(&delay,nullptr);}
        }
        const auto view=printer.view();
        if(progress!=Q::delivered||view.network!=identity||!view.observation.activity||
           view.observation.activity->value!=pa::PrinterActivity::printing||
           !view.observation.progress_permille||view.observation.progress_permille->value!=500||
           view.observation.chamber_milli_c||view.revisions.activity!=1||view.revisions.progress!=1||
           printer.step_http()!=Q::refused)
            fail("printer advisory delivery");
        w.network=false;
        if(printer.view().network||printer.view().observation.activity)fail("printer lost network");
        printer.close();
        std::printf("THERMION_TLS_ADVISORY %s PASS\n",moon?"moonraker":"prusalink");
        std::printf("THERMION_TLS_PRINTER_OWNER %s PASS\n",moon?"moonraker":"prusalink");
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
