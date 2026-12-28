#include "sdk_local_tls.hpp"
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#include "mbedtls/ssl.h"
#include "mbedtls/x509.h"
#if !defined(CONFIG_ESP_TLS_USING_MBEDTLS) || !CONFIG_ESP_TLS_USING_MBEDTLS
#error Mbed TLS backend required for certificate evidence
#endif
#if defined(CONFIG_IDF_TARGET_LINUX)
#include <arpa/inet.h>
#include <sys/socket.h>
#else
#include "lwip/inet.h"
#include "lwip/sockets.h"
#endif
#include <algorithm>
#include <charconv>
#include <cstring>
#include <sodium.h>
#include "thm/http_response_reader.hpp"
namespace thm::qualification {
using namespace candidate;
namespace {
struct Busy{bool& b;explicit Busy(bool& flag) noexcept:b(flag){b=true;}~Busy(){b=false;}};
}
void SdkLocalTls::retire(bool delivered) noexcept {
    attempted_=true;verified_=false;
    if(tls_){auto* old=tls_;tls_=nullptr;(void)esp_tls_conn_destroy(old);}
    if(trust_claimed_){
        trust_claimed_=false;
        const LanTlsAdmission request{endpoint_,response_.token,status_query_,name_.data(),ca_sha256_,deadline_};
        trust_.finish(trust_.context,request,delivered);
    }
    config_={};name_.fill(0);identity_={};last_=deadline_=0;last_wall_=0;port_=0;
    endpoint_={};interface_={};trust_={};ca_sha256_.fill(0);
    response_={};request_.fill(0);request_size_=sent_=0;query_started_=query_complete_=status_started_=false;
}
void SdkLocalTls::close() noexcept {if(!busy_)retire();}
bool SdkLocalTls::live() noexcept {
    const auto now=platform_monotonic_tick();
    if(!platform_within_deadline(now,last_,deadline_)||!wall_.context||!wall_.read)return false;
    const auto trusted=wall_.read(wall_.context);
    // SDK X.509 validity uses system wall time. Do not set it here and
    // do not admit a missing/regressed or discrepant trusted clock.
    const auto actual=std::time(nullptr);
    if(!trusted||*trusted<=0||actual!=*trusted||*trusted<last_wall_)return false;
    const auto sample=platform_monotonic_tick();
    if(!platform_within_deadline(sample,*now,deadline_)||
       addressed_identity(network_.current(sample),sample)!=identity_)return false;
    const auto observed=platform_monotonic_tick();
    if(!platform_within_deadline(observed,*sample,deadline_))return false;
    if(endpoint_.peer){
        const LanTlsAdmission request{endpoint_,response_.token,status_query_,name_.data(),ca_sha256_,deadline_};
        if(!trust_.configured())return false;
        if(!trust_claimed_){
            if(!trust_.claim(trust_.context,request,*observed))return false;
            trust_claimed_=true;
        }else if(!trust_.check(trust_.context,request,*observed))return false;
        // The borrowed CA is immutable by contract. Check its approved
        // digest after all callbacks until SDK negotiation completes.
        if(!verified_){
            std::array<unsigned char,32> actual_ca{};
            if(crypto_hash_sha256(actual_ca.data(),config_.cacert_buf,config_.cacert_bytes)!=0||
               actual_ca!=ca_sha256_)return false;
        }
    }
    const auto fresh=platform_monotonic_tick();
    if(!platform_within_deadline(fresh,*observed,deadline_))return false;
    last_=*fresh;last_wall_=*trusted;return true;
}
bool SdkLocalTls::begin(std::uint16_t port,std::string_view name,
    std::span<unsigned char const> ca,NetworkIdentity identity,NetworkTick duration,bool approval) noexcept {
    const auto now=platform_monotonic_tick(),deadline=platform_deadline(now,duration);
    return deadline&&begin_until(port,name,ca,identity,*now,*deadline,approval);
}
bool SdkLocalTls::begin_until(std::uint16_t port,std::string_view name,
    std::span<unsigned char const> ca,NetworkIdentity identity,NetworkTick start,NetworkTick deadline,bool approval,
    LanTlsEndpoint endpoint,LanTlsTrustPort trust,SessionToken token,ReadOnlyQuery query) noexcept {
    if(busy_||attempted_)return false;
    Busy guard(busy_);
    if(!approval||!port||!valid_tls_name(name)||ca.empty()||ca.size()>4096||
       !identity.link||!identity.address||deadline<=start||deadline-start>1000000)return false;
    if(endpoint.peer&&(!valid_lan_endpoint(endpoint)||endpoint.port!=port||!trust.configured()||
       token.network!=identity||token.lane!=TransportLane::http||!token.session||!token.operation||
       read_only_query_path(query).empty()||
       std::char_traits<char>::length(endpoint.interface.data())>=sizeof(interface_.ifr_name)))return false;
    attempted_=true;
    // Snapshot name before any borrowed callback. The CA is caller-owned
    // immutable DER, not a mutable network-supplied certificate.
    std::copy(name.begin(),name.end(),name_.begin());port_=port;identity_=identity;
    last_=start;deadline_=deadline;
    config_.cacert_buf=ca.data();config_.cacert_bytes=static_cast<unsigned int>(ca.size());
    if(endpoint.peer){
        endpoint_=endpoint;trust_=trust;status_query_=query;response_.token=token;status_started_=true;
        // Pinned ESP-TLS applies SO_BINDTODEVICE before TCP connect and
        // aborts on failure. No default-interface retry is permitted.
        const auto n=std::char_traits<char>::length(endpoint_.interface.data());
        std::copy_n(endpoint_.interface.data(),n,interface_.ifr_name);
        config_.if_name=&interface_;
        if(crypto_hash_sha256(ca_sha256_.data(),ca.data(),ca.size())!=0){retire();return false;}
    }
    if(!live()){retire();return false;}
    config_.common_name=name_.data();config_.skip_common_name=false;
    config_.non_block=true;config_.timeout_ms=1;config_.addr_family=ESP_TLS_AF_INET;
    // Fail closed if X.509 date checking is not actually configured.
#if !defined(CONFIG_MBEDTLS_HAVE_TIME_DATE) || !CONFIG_MBEDTLS_HAVE_TIME_DATE
#error SDK certificate date verification required
#endif
    tls_=esp_tls_init();
    if(!tls_||!live()){retire();return false;}
    return true;
}
SdkTlsProgress SdkLocalTls::step() noexcept {
    using P=SdkTlsProgress;
    if(busy_||!tls_)return P::refused;
    Busy guard(busy_);
    if(!live()){retire();return P::refused;}
    if(verified_)return P::verified;
    // Numeric endpoint only; never pass the certificate name to DNS.
    std::array<char,16> numeric{};
    in_addr remote{};remote.s_addr=htonl(endpoint_.peer?endpoint_.peer:INADDR_LOOPBACK);
    if(!inet_ntop(AF_INET,&remote,numeric.data(),static_cast<socklen_t>(numeric.size()))){retire();return P::refused;}
    const int result=esp_tls_conn_new_async(numeric.data(),static_cast<int>(std::strlen(numeric.data())),
                                          static_cast<int>(port_),&config_,tls_);
    if(result<0){
        esp_tls_error_handle_t error{};
        int code{},flags{};
        if(esp_tls_get_error_handle(tls_,&error)==ESP_OK&&error){
            (void)esp_tls_get_and_clear_last_error(error,&code,&flags);
            if(code==-MBEDTLS_ERR_X509_CERT_VERIFY_FAILED){
                // ESP-TLS may omit certificate flags when no completed
                // peer session exists. Read the public Mbed TLS result
                // from the still-owned negotiating session, not a guessed
                // reason. The unavailable sentinel is never evidence.
                const auto* ssl=static_cast<mbedtls_ssl_context const*>(esp_tls_get_ssl_context(tls_));
                if(ssl){
                    const auto observed=mbedtls_ssl_get_verify_result(ssl);
                    if(observed!=std::numeric_limits<std::uint32_t>::max())
                        certificate_flags_=observed;
                }
                if(!certificate_flags_&&flags>0)
                    certificate_flags_=static_cast<std::uint32_t>(flags);
            }
        }
        retire();return P::refused;
    }
    if(!live()){retire();return P::refused;}
    if(result==0)return P::pending;
    if(result!=1){retire();return P::refused;}
    // Successful TLS alone must not substitute for the selected endpoint.
    int fd=-1;
    sockaddr_in peer{};socklen_t len=sizeof(peer);
    if(esp_tls_get_conn_sockfd(tls_,&fd)!=ESP_OK||fd<0||
       getpeername(fd,reinterpret_cast<sockaddr*>(&peer),&len)!=0||
       len!=sizeof(peer)||peer.sin_family!=AF_INET||
       ntohl(peer.sin_addr.s_addr)!=(endpoint_.peer?endpoint_.peer:INADDR_LOOPBACK)||ntohs(peer.sin_port)!=port_){
        retire();return P::refused;
    }
    if(endpoint_.peer){
#if defined(CONFIG_IDF_TARGET_LINUX)
        // Linux exposes the actual socket binding. lwIP implements the
        // setter but not this getter; its pre-connect error is authoritative.
        std::array<char,16> bound{};socklen_t bound_size=sizeof(bound);
        if(getsockopt(fd,SOL_SOCKET,SO_BINDTODEVICE,bound.data(),&bound_size)!=0||
           !bound_size||bound_size>bound.size()||bound.back()!=0||
           bound!=endpoint_.interface){retire();return P::refused;}
#endif
        sockaddr_in source{};socklen_t size=sizeof(source);
        if(getsockname(fd,reinterpret_cast<sockaddr*>(&source),&size)!=0||
           size!=sizeof(source)||source.sin_family!=AF_INET||
           ntohl(source.sin_addr.s_addr)!=endpoint_.source){retire();return P::refused;}
    }
    if(!live()){retire();return P::refused;}
    verified_=true;return P::verified;
}
bool SdkLocalTls::begin_query(ReadOnlyQuery query,SessionToken token) noexcept {
    if(busy_||!tls_||!verified_||query_started_)return false;
    Busy guard(busy_);
    const auto path=read_only_query_path(query);
    if((status_started_&&(query!=status_query_||token!=response_.token))||
       path.empty()||token.lane!=TransportLane::http||token.network!=identity_||
       !token.session||!token.operation)return false;
    if(!live()){retire();return false;}
    auto append=[&](std::string_view part) noexcept {
        if(part.size()>request_.size()-request_size_)return false;
        for(char ch:part)request_[request_size_++]=ch;
        return true;
    };
    std::array<char,5> digits{};
    const auto number=std::to_chars(digits.data(),digits.data()+digits.size(),port_);
    if(number.ec!=std::errc{}||!append("GET ")||!append(path)||
       !append(" HTTP/1.1\r\nHost: ")||!append(name_.data())||!append(":")||
       !append({digits.data(),static_cast<std::size_t>(number.ptr-digits.data())})||
       !append("\r\nAccept: application/json\r\nConnection: close\r\n\r\n")){
        retire();return false;
    }
    response_.token=token;query_started_=true;return true;
}
SdkTlsQueryProgress SdkLocalTls::step_query() noexcept {
    using P=SdkTlsQueryProgress;
    if(busy_||!tls_||!verified_||!query_started_)return P::refused;
    Busy guard(busy_);
    if(!live()){retire();return P::refused;}
    if(query_complete_)return P::delivered;
    auto* ssl=static_cast<mbedtls_ssl_context*>(esp_tls_get_ssl_context(tls_));
    if(!ssl){retire();return P::refused;}
    if(sent_<request_size_){
        // Same buffer and length retained across WANT_READ/WANT_WRITE.
        const auto n=mbedtls_ssl_write(ssl,reinterpret_cast<unsigned char const*>(request_.data()+sent_),request_size_-sent_);
        if(!live()){retire();return P::refused;}
        if(n==MBEDTLS_ERR_SSL_WANT_READ||n==MBEDTLS_ERR_SSL_WANT_WRITE)return P::pending;
        if(n<=0||static_cast<std::size_t>(n)>request_size_-sent_){retire();return P::refused;}
        sent_+=static_cast<std::size_t>(n);return P::pending;
    }
    unsigned char extra{};
    const auto room=response_.bytes.size()-response_.size;
    auto* dst=room?response_.bytes.data()+response_.size:&extra;
    // ESP-TLS's wrapper maps close_notify to zero, indistinguishable from
    // raw EOF. Require authenticated TLS closure, not TCP truncation.
    const auto n=mbedtls_ssl_read(ssl,dst,room?room:std::size_t{1});
    if(!live()){retire();return P::refused;}
    if(n==MBEDTLS_ERR_SSL_WANT_READ||n==MBEDTLS_ERR_SSL_WANT_WRITE)return P::pending;
    if(n==MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY){
        if(!parse_http_response(response_)||!live()){retire();return P::refused;}
        query_complete_=true;return P::delivered;
    }
    if(n<=0||static_cast<std::size_t>(n)>room){retire();return P::refused;}
    response_.size+=static_cast<std::size_t>(n);return P::pending;
}
bool SdkLocalTls::begin_status_until(std::uint16_t port,std::string_view name,std::span<unsigned char const> ca,
    ReadOnlyQuery query,SessionToken token,NetworkTick start,NetworkTick deadline,bool approval) noexcept {
    if(read_only_query_path(query).empty()||token.lane!=TransportLane::http||!token.session||!token.operation)
        return false;
    if(!begin_until(port,name,ca,token.network,start,deadline,approval))return false;
    status_query_=query;response_.token=token;status_started_=true;return true;
}
bool SdkLocalTls::begin_lan_status_until(LanTlsEndpoint endpoint,std::string_view name,
    std::span<unsigned char const> ca,LanTlsTrustPort trust,ReadOnlyQuery query,
    SessionToken token,NetworkTick start,NetworkTick deadline,bool approval) noexcept {
    return valid_lan_endpoint(endpoint)&&trust.configured()&&
        begin_until(endpoint.port,name,ca,token.network,start,deadline,approval,endpoint,trust,token,query);
}
SdkTlsQueryProgress SdkLocalTls::step_status() noexcept {
    using P=SdkTlsQueryProgress;
    if(busy_||!status_started_)return P::refused;
    if(query_started_)return step_query();
    const auto progress=step();
    if(progress==SdkTlsProgress::pending)return P::pending;
    if(progress!=SdkTlsProgress::verified||!begin_query(status_query_,response_.token)){
        close();return P::refused;
    }
    return P::pending;
}
std::optional<SessionPayload> SdkLocalTls::take_query() noexcept {
    std::optional<SessionPayload> result{std::in_place};
    if(!take_query_into(*result))result.reset();
    return result;
}
bool SdkLocalTls::take_query_into(SessionPayload& result) noexcept {
    if(busy_||!tls_||!query_complete_)return false;
    Busy guard(busy_);
    if(!live()){retire();return false;}
    result=response_;retire(true);return true;
}
}
#endif
