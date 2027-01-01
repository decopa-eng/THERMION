#include "linux_web_preview_checks.hpp"
#include "linux_web_preview.hpp"
#include "selected_runtime.hpp"
#include <arpa/inet.h>
#include <array>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <limits>
#include <poll.h>
#include <string>
#include <type_traits>
#include <utility>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
namespace thm::qualification {
namespace {
unsigned refused(unsigned passed,int line) noexcept {
    std::fprintf(stderr,"THERMION_SDK_WEB_LOOPBACK_FAIL passed=%u line=%d errno=%d\n",passed,line,errno);
    return passed;
}
// The SDK Linux scheduler can interrupt POSIX test-harness sleeps and
// observations. Do not treat an interrupted sleep as elapsed time.
bool wait_us(candidate::NetworkTick duration) noexcept {
    const auto end=platform_deadline(platform_monotonic_tick(),duration);
    if(!end)return false;
    for(unsigned attempt=0;attempt<1000;++attempt){
        const auto now=platform_monotonic_tick();
        if(!now)return false;
        if(*now>=*end)return true;
        const auto remaining=*end-*now;
        const timespec wait{static_cast<time_t>(remaining/1000000),
            static_cast<long>((remaining%1000000)*1000)};
        if(::nanosleep(&wait,nullptr)<0&&errno!=EINTR)return false;
    }
    return false;
}
// Actual fixture-owned loopback listener; its accepted witness is consumed
// directly. No raw listener or accepted fd is exported to the caller.
bool connect_peer(int& peer,std::uint16_t port) noexcept {
    if(!port)return false;
    peer=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(peer<0)return false;
    sockaddr_in addr{};addr.sin_family=AF_INET;
    addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);addr.sin_port=htons(port);
    const auto connected=::connect(peer,reinterpret_cast<sockaddr*>(&addr),sizeof(addr));
    return connected==0||errno==EINTR;
}
std::optional<LinuxPreviewAccepted> accept_peer(LinuxPreviewListener& listener,
    LinuxPreviewScopeAuthority& authority) noexcept {
    for(unsigned n=0;n<64;++n){
        auto accepted=listener.accept_once(authority);
        if(accepted.state==LinuxPreviewAcceptState::accepted)return std::move(accepted.witness);
        if(accepted.state!=LinuxPreviewAcceptState::waiting||accepted.witness)return {};
        if(!wait_us(1000))break;
    }
    return {};
}
struct LocalPeer {
    int fd{-1};
    ~LocalPeer(){if(fd>=0)(void)::close(fd);}
    LocalPeer() noexcept=default;
    LocalPeer(LocalPeer const&)=delete;
    LocalPeer& operator=(LocalPeer const&)=delete;
};
struct IntakePair {
    int peer{-1};
    std::optional<LinuxPreviewAccepted> owner{};
    explicit IntakePair(LinuxPreviewScopeAuthority& authority) noexcept {
        LinuxPreviewListener listener;
        if(!listener.valid()||!connect_peer(peer,listener.port()))return;
        auto accepted=accept_peer(listener,authority);
        if(accepted)owner.emplace(std::move(*accepted));
    }
    ~IntakePair(){if(peer>=0)(void)::close(peer);}
    IntakePair(IntakePair const&)=delete;
    IntakePair& operator=(IntakePair const&)=delete;
    [[nodiscard]] bool valid() const noexcept{return peer>=0&&owner&&owner->valid();}
};
static_assert(!std::is_constructible_v<LinuxPreviewListener,int>);
static_assert(!std::is_copy_constructible_v<LinuxPreviewListener>);
static_assert(!std::is_move_constructible_v<LinuxPreviewListener>);
static_assert(!std::is_constructible_v<LinuxPreviewAccepted,int>);
static_assert(!std::is_constructible_v<LinuxWebPreview,int&,WebTransferScope,WebTransferBudget,LinuxPreviewAdmission>);
static_assert(!std::is_constructible_v<LinuxWebPreview,int&,WebTransferScope,WebTransferBudget,WebPreviewPlan const&,LinuxPreviewAdmission>);
static_assert(!std::is_constructible_v<LinuxWebPreview,LinuxPreviewAccepted&&,WebTransferScope,WebTransferBudget,LinuxPreviewAdmission>);
static_assert(!std::is_constructible_v<LinuxWebPreview,LinuxPreviewAccepted&&,WebTransferBudget,WebPreviewPlan const&,LinuxPreviewAdmission>);
struct Approval {
    SelectedRuntimeRoot* root;
    unsigned reads{},delay_at{},deny_at{};
    bool allowed{true};
    LinuxPreviewAdmission port() noexcept {
        return {this,[](void* p) noexcept {
            auto& self=*static_cast<Approval*>(p);
            ++self.reads;
            if(self.reads==self.delay_at){
                // Deliberate test-only late admission callback. Real clock,
                // not a forged tick. The send already accepted bytes.
                if(!wait_us(350000))return false;
            }
            if(self.reads==self.deny_at)self.allowed=false;
            return self.root->local_web_preview(self.allowed,WebMethod::head,false,{}).status()==200;
        }};
    }
};
struct Wire {
    // Linux test-only capture: packer's 8192-byte maximum gzip plus bounded
    // framing and one overflow byte so reaching the cap cannot masquerade as EOF.
    std::array<char,8192+512+1> bytes{};
    std::size_t size{};
    bool eof{};
    [[nodiscard]] std::string_view text() const noexcept{return {bytes.data(),size};}
};
Wire const& read_wire(int fd) noexcept {
    // Serialized fixture-only buffer; avoid a large SDK main task frame.
    static Wire wire;
    wire.size=0;wire.eof=false;
    const auto deadline=platform_deadline(platform_monotonic_tick(),1000000);
    for(unsigned n=0;n<1000&&wire.size<wire.bytes.size();++n){
        const auto now=platform_monotonic_tick();
        if(!now||!deadline||*now>=*deadline)break;
        pollfd p{fd,POLLIN,0};
        const auto polled=::poll(&p,1,20);
        if(polled<0&&errno!=EINTR)break;
        if(polled<=0)continue;
        const auto got=::recv(fd,wire.bytes.data()+wire.size,wire.bytes.size()-wire.size,MSG_DONTWAIT);
        if(got==0){wire.eof=true;break;}
        if(got<0){
            if(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK)continue;
            break;
        }
        wire.size+=static_cast<std::size_t>(got);
    }
    return wire;
}
bool no_bytes(int fd) noexcept {
    char byte{};
    for(unsigned n=0;n<64;++n){
        const auto got=::recv(fd,&byte,1,MSG_DONTWAIT);
        if(got<0&&errno==EINTR)continue;
        return got<0&&(errno==EAGAIN||errno==EWOULDBLOCK);
    }
    return false;
}
std::string expected_header(std::size_t size){
    return "HTTP/1.1 200 OK\r\nContent-Length: "+std::to_string(size)+
           "\r\nContent-Type: text/html; charset=utf-8\r\nContent-Encoding: gzip\r\n"
           "Cache-Control: no-store\r\nVary: Accept-Encoding\r\nConnection: close\r\n\r\n";
}
bool terminal_clean(LinuxWebPreview const& response) noexcept {
    return !response.ready()&&response.cleanup()==WebCleanup::released;
}
bool write_request(int peer,std::string_view wire) noexcept {
    for(unsigned n=0;n<64&&!wire.empty();++n){
        const auto sent=::send(peer,wire.data(),wire.size(),MSG_DONTWAIT|MSG_NOSIGNAL);
        if(sent>0)wire.remove_prefix(static_cast<std::size_t>(sent));
        else if(sent<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK)){
            if(!wait_us(1000))return false;
        }else return false;
    }
    return wire.empty();
}
bool progressed(LinuxWebPreview& response,WebTransferScope scope) noexcept {
    for(unsigned n=0;n<64;++n){
        const auto step=response.step(scope);
        if(step==WebStep::progressed)return true;
        if(step!=WebStep::blocked||!wait_us(1000))return false;
    }
    return false;
}
void finish_request(LinuxWebPreview& response,WebTransferScope scope) noexcept {
    for(unsigned n=0;n<128&&response.ready();++n)
        if(response.step(scope)==WebStep::blocked&&!wait_us(1000))break;
}
// Feed the real canonical request and observe intake completion without
// taking a response step. Tests below set delay/denial relative to this
// exact transition, not to a forged plan or a fixed receive syscall count.
bool start_request(LinuxWebPreview& response,WebTransferScope scope,int peer,bool body) noexcept {
    constexpr std::string_view get_wire="GET / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: gzip\r\n\r\n";
    constexpr std::string_view head_wire="HEAD / HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
    if(!response.intake_pending()||!write_request(peer,body?get_wire:head_wire)||
       ::shutdown(peer,SHUT_WR)!=0)return false;
    for(unsigned n=0;n<64&&response.intake_pending();++n){
        const auto step=response.step(scope);
        if(step==WebStep::blocked){if(!wait_us(1000))return false;}
        else if(step!=WebStep::progressed)return false;
    }
    return response.ready()&&!response.intake_pending()&&no_bytes(peer);
}
// Actual selected-root admission, real TCP request bytes, one unique scope
// and one descriptor owner. No external listener or real credential.
unsigned intake_checks(SelectedRuntimeRoot& root,WebPreviewPlan const& get,
    std::string const& header,LinuxPreviewScopeAuthority& authority) noexcept {
    constexpr WebTransferBudget budget{1000000,500000};
    constexpr std::string_view get_wire="GET / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: gzip\r\n\r\n";
    constexpr std::string_view head_wire="HEAD / HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
    unsigned passed{};
    for(bool body:{true,false}){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};
        const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
        const auto reads=approval.reads;
        if(!response.ready()||pair.owner->valid()||response.cleanup()!=WebCleanup::pending||
           response.step({scope.connection,2})!=WebStep::ignored||approval.reads!=reads)
            return refused(passed,__LINE__);
        const auto wire=body?get_wire:head_wire;
        if(!write_request(pair.peer,wire.substr(0,7))||!progressed(response,scope)||
           !no_bytes(pair.peer)||!write_request(pair.peer,wire.substr(7))||
           !progressed(response,scope)||!no_bytes(pair.peer))return refused(passed,__LINE__);
        // A complete but not EOF-framed header cannot admit a response.
        for(unsigned n=0;n<8;++n){
            const auto step=response.step(scope);
            if(step==WebStep::terminal||!no_bytes(pair.peer))return refused(passed,__LINE__);
        }
        if(::shutdown(pair.peer,SHUT_WR)!=0)return refused(passed,__LINE__);
        finish_request(response,scope);
        const auto& result=read_wire(pair.peer);
        if(!terminal_clean(response)||response.end()!=WebLifecycleEnd::complete||
           !result.eof||!result.text().starts_with(header)||
           result.size!=header.size()+(body?get.content_length():0)||
           response.acknowledged()!=(body?get.content_length():0))return refused(passed,__LINE__);
        if(body){
            for(std::size_t off=0;off<get.content_length();){
                const auto bytes=get.chunk(off,512);
                if(bytes.empty()||std::memcmp(result.bytes.data()+header.size()+off,bytes.data(),bytes.size()))
                    return refused(passed,__LINE__);
                off+=bytes.size();
            }
        }
        ++passed;
    }
    const std::array<std::string_view,6> invalid{{
        "", "GET /control HTTP/1.1\r\nHost: thermion.local\r\n\r\n",
        "POST / HTTP/1.1\r\nHost: thermion.local\r\n\r\n",
        "GET / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: gzip;q=0\r\n\r\n",
        "GET / HTTP/1.1\r\nHost: thermion.local\r\nHost: thermion.local\r\n\r\n",
        "GET / HTTP/1.1\r\nHost: thermion.local\r\n\r\nGET / HTTP/1.1\r\nHost: thermion.local\r\n\r\n"
    }};
    for(auto wire:invalid){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};
        const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
        if(!response.ready()||!write_request(pair.peer,wire)||::shutdown(pair.peer,SHUT_WR)!=0)
            return refused(passed,__LINE__);
        finish_request(response,scope);const auto& result=read_wire(pair.peer);
        if(!terminal_clean(response)||response.end()!=WebLifecycleEnd::faulted||
           !result.eof||result.size||response.acknowledged())
            return refused(passed,__LINE__);
        ++passed;
    }
    for(bool overflow:{false,true}){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};
        const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
        // Delayed trailing request data, including one-byte overflow.
        const auto tail=overflow?std::string(257-get_wire.size(),'x'):std::string("x");
        if(!write_request(pair.peer,get_wire)||!progressed(response,scope)||!no_bytes(pair.peer)||
           !write_request(pair.peer,tail)||::shutdown(pair.peer,SHUT_WR)!=0)
            return refused(passed,__LINE__);
        finish_request(response,scope);const auto& result=read_wire(pair.peer);
        if(!terminal_clean(response)||response.end()!=WebLifecycleEnd::faulted||
           result.size||response.acknowledged())return refused(passed,__LINE__);
        ++passed;
    }
    for(bool expire:{true,false}){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};
        const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),expire?WebTransferBudget{1000000,100000}:budget,
            approval.port());
        if(!response.ready()||!write_request(pair.peer,get_wire)||!progressed(response,scope)||
           !no_bytes(pair.peer))return refused(passed,__LINE__);
        if(expire){if(!wait_us(150000))return refused(passed,__LINE__);}
        else approval.allowed=false;
        if(::shutdown(pair.peer,SHUT_WR)!=0)return refused(passed,__LINE__);
        finish_request(response,scope);
        const auto& result=read_wire(pair.peer);
        if(!terminal_clean(response)||response.end()!=WebLifecycleEnd::faulted||
           !result.eof||result.size||response.acknowledged()||
           response.step(scope)!=WebStep::ignored)return refused(passed,__LINE__);
        ++passed;
    }
    {
        // The raw-fd accept seam is now private. Empty/closed owner
        // calls must not mint a scope or affect another listener.
        LinuxPreviewListener listener;
        const auto before=authority.high_water();
        if(!listener.valid()||!listener.port()||listener.accept_once(authority).state!=LinuxPreviewAcceptState::waiting||
           authority.high_water()!=before)return refused(passed,__LINE__);
        listener.close();listener.close();
        if(listener.valid()||listener.port()||listener.accept_once(authority).state!=LinuxPreviewAcceptState::retired||
           authority.high_water()!=before)return refused(passed,__LINE__);
        ++passed;
    }
    {
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
        const auto reads=approval.reads;
        LinuxWebPreview duplicate(std::move(*pair.owner),budget,approval.port());
        if(!response.ready()||pair.owner->valid()||duplicate.ready()||
           duplicate.end()!=WebLifecycleEnd::faulted||approval.reads!=reads)return refused(passed,__LINE__);
        response.cancel(scope);
        const auto& result=read_wire(pair.peer);
        if(!terminal_clean(response)||result.size||!result.eof)return refused(passed,__LINE__);
        ++passed;
    }
    // Actual accepted descriptor age is part of the original connection
    // lifetime and idle budget, even before the response owner is created.
    // No queued request may renew either budget at ownership transfer.
    for(bool lifetime:{true,false}){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        if(!write_request(pair.peer,head_wire)||::shutdown(pair.peer,SHUT_WR)!=0||
           !wait_us(150000))return refused(passed,__LINE__);
        LinuxWebPreview response(std::move(*pair.owner),
            lifetime?WebTransferBudget{100000,1000000}:WebTransferBudget{1000000,100000},
            approval.port());
        finish_request(response,scope);
        const auto& result=read_wire(pair.peer);
        std::fprintf(stderr,"THERMION_SDK_WEB_ACCEPT_HANDOFF lifetime=%u wire_bytes=%zu admission_reads=%u cleanup=%u\n",
            lifetime?1U:0U,result.size,approval.reads,static_cast<unsigned>(response.cleanup()));
        if(!terminal_clean(response)||response.end()!=WebLifecycleEnd::faulted||
           pair.owner->valid()||approval.reads||result.size||response.acknowledged()||
           response.step(scope)!=WebStep::ignored)return refused(passed,__LINE__);
        ++passed;
    }
    {
        // Two actual accepted sockets in one authority domain. A stale
        // event from a retired connection must not cancel or read the new.
        IntakePair first(authority);if(!first.valid())return refused(passed,__LINE__);
        Approval approval{&root};
        const auto stale=first.owner->scope();
        LinuxWebPreview old(std::move(*first.owner),budget,approval.port());
        old.cancel(stale);
        if(!terminal_clean(old))return refused(passed,__LINE__);
        IntakePair second(authority);if(!second.valid())return refused(passed,__LINE__);
        const auto fresh=second.owner->scope();
        LinuxWebPreview current(std::move(*second.owner),budget,approval.port());
        const auto reads=approval.reads;
        current.cancel(stale);
        const auto ignored=current.step(stale)==WebStep::ignored;
        std::fprintf(stderr,"THERMION_SDK_WEB_SCOPE_REUSE distinct=%u stale_ignored=%u live=%u\n",
            stale!=fresh?1U:0U,ignored?1U:0U,current.ready()?1U:0U);
        if(stale==fresh||fresh.connection<=stale.connection||!current.ready()||
           !ignored||approval.reads!=reads||!no_bytes(second.peer))return refused(passed,__LINE__);
        if(!write_request(second.peer,head_wire)||::shutdown(second.peer,SHUT_WR)!=0)return refused(passed,__LINE__);
        finish_request(current,fresh);const auto& result=read_wire(second.peer);
        if(!terminal_clean(current)||current.end()!=WebLifecycleEnd::complete||
           !result.eof||result.text()!=header)return refused(passed,__LINE__);
        ++passed;
    }
    {
        // Exhaustion is an ordinary fail-closed result, not wrap to zero.
        LinuxPreviewScopeAuthority last(std::numeric_limits<std::uint64_t>::max()-1);
        IntakePair first(last);if(!first.valid()||first.owner->scope().connection!=
           std::numeric_limits<std::uint64_t>::max())return refused(passed,__LINE__);
        first.owner.reset();
        // One actual queued connection to a fresh listener; failed mint
        // closes accepted descriptor, so the peer immediately sees EOF.
        LinuxPreviewListener listener;LocalPeer exhausted;
        if(!listener.valid()||!connect_peer(exhausted.fd,listener.port()))return refused(passed,__LINE__);
        LinuxPreviewAcceptState state=LinuxPreviewAcceptState::waiting;
        for(unsigned i=0;i<64&&state==LinuxPreviewAcceptState::waiting;++i){
            auto result=listener.accept_once(last);state=result.state;
            if(result.witness)return refused(passed,__LINE__);
            if(state==LinuxPreviewAcceptState::waiting&&!wait_us(1000))return refused(passed,__LINE__);
        }
        if(state!=LinuxPreviewAcceptState::exhausted||last.high_water()!=
           std::numeric_limits<std::uint64_t>::max())return refused(passed,__LINE__);
        const auto& result=read_wire(exhausted.fd);
        std::fprintf(stderr,"THERMION_SDK_WEB_ACCEPT_EXHAUSTED exact=1 bytes=%zu eof=%u\n",result.size,result.eof?1U:0U);
        if(result.size||!result.eof)return refused(passed,__LINE__);
        ++passed;
    }
    {
        // The retired owner cannot consume a connection on a newly
        // created listener, irrespective of numeric descriptor reuse.
        LinuxPreviewListener stale;
        if(!stale.valid())return refused(passed,__LINE__);
        stale.close();
        LinuxPreviewListener fresh;
        LocalPeer peer;
        if(!fresh.valid()||!connect_peer(peer.fd,fresh.port()))return refused(passed,__LINE__);
        const auto before=authority.high_water();
        const bool ignored=stale.accept_once(authority).state==LinuxPreviewAcceptState::retired;
        stale.close();
        auto accepted=accept_peer(fresh,authority);
        std::fprintf(stderr,"THERMION_SDK_WEB_LISTENER_RETIRE stale_ignored=%u fresh_accepted=%u scope_delta=%llu\n",
            ignored?1U:0U,accepted?1U:0U,
            static_cast<unsigned long long>(authority.high_water()-before));
        if(!ignored||!accepted||authority.high_water()!=before+1)return refused(passed,__LINE__);
        const auto scope=accepted->scope();Approval approval{&root};
        LinuxWebPreview response(std::move(*accepted),budget,approval.port());
        if(!response.ready()||!write_request(peer.fd,head_wire)||::shutdown(peer.fd,SHUT_WR)!=0)
            return refused(passed,__LINE__);
        finish_request(response,scope);
        const auto& result=read_wire(peer.fd);
        if(!terminal_clean(response)||response.end()!=WebLifecycleEnd::complete||
           !result.eof||result.text()!=header)return refused(passed,__LINE__);
        ++passed;
    }
    {
        // One persistent listener can accept separate scopes. Closing it
        // must not revoke or close the two already transferred sockets.
        LinuxPreviewListener listener;
        LocalPeer first,second;
        if(!listener.valid()||!connect_peer(first.fd,listener.port()))return refused(passed,__LINE__);
        auto a=accept_peer(listener,authority);
        if(!a||!connect_peer(second.fd,listener.port()))return refused(passed,__LINE__);
        auto b=accept_peer(listener,authority);
        if(!b||a->scope()==b->scope())return refused(passed,__LINE__);
        const auto sa=a->scope(),sb=b->scope();
        listener.close();
        Approval approval{&root};
        LinuxWebPreview ra(std::move(*a),budget,approval.port()),rb(std::move(*b),budget,approval.port());
        if(!ra.ready()||!rb.ready()||!write_request(first.fd,head_wire)||
           !write_request(second.fd,head_wire)||::shutdown(first.fd,SHUT_WR)!=0||
           ::shutdown(second.fd,SHUT_WR)!=0)return refused(passed,__LINE__);
        finish_request(ra,sa);finish_request(rb,sb);
        const auto& result_a=read_wire(first.fd);
        if(!terminal_clean(ra)||ra.end()!=WebLifecycleEnd::complete||
           !result_a.eof||result_a.text()!=header)return refused(passed,__LINE__);
        const auto& result_b=read_wire(second.fd);
        if(!terminal_clean(rb)||rb.end()!=WebLifecycleEnd::complete||
           !result_b.eof||result_b.text()!=header)return refused(passed,__LINE__);
        ++passed;
    }
    {
        LinuxPreviewListener listener;
        const auto before=authority.high_water();
        auto empty=listener.accept_once(authority);
        if(empty.state!=LinuxPreviewAcceptState::waiting||empty.witness||
           authority.high_water()!=before)return refused(passed,__LINE__);
        LocalPeer peer;if(!connect_peer(peer.fd,listener.port()))return refused(passed,__LINE__);
        auto accepted=accept_peer(listener,authority);
        if(!accepted||authority.high_water()!=before+1)return refused(passed,__LINE__);
        auto idle=listener.accept_once(authority);
        listener.close();auto retired=listener.accept_once(authority);
        if(idle.state!=LinuxPreviewAcceptState::waiting||idle.witness||
           retired.state!=LinuxPreviewAcceptState::retired||retired.witness||
           authority.high_water()!=before+1)return refused(passed,__LINE__);
        accepted.reset();const auto& wire=read_wire(peer.fd);
        std::fprintf(stderr,"THERMION_SDK_WEB_ACCEPT_STATES waiting=1 accepted=1 retired=1 bytes=%zu\n",wire.size);
        if(wire.size||!wire.eof)return refused(passed,__LINE__);
        ++passed;
    }
    // Invalid prefixes without EOF cannot occupy the only service slot
    // until the request lifetime. Actual peer remains write-open.
    for(std::string_view malformed:std::array<std::string_view,4>{
        "POST ", "GET /wrong", "HEAD / HTTP/1.1\r\nHost: other", 
        "HEAD / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: gzip\n"}){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
        if(!response.ready()||!write_request(pair.peer,malformed))return refused(passed,__LINE__);
        for(unsigned n=0;n<64&&response.ready();++n){
            const auto step=response.step(scope);
            if(step==WebStep::blocked&&!wait_us(1000))return refused(passed,__LINE__);
        }
        const auto& wire=read_wire(pair.peer);
        if(!terminal_clean(response)||response.end()!=WebLifecycleEnd::faulted||
           wire.size||!wire.eof||response.acknowledged())return refused(passed,__LINE__);
        ++passed;
    }
    // A syntactically complete but unservable negotiation cannot become
    // valid by appending bytes. Refuse promptly with the peer write-open.
    for(std::string_view encoding:std::array<std::string_view,3>{"br","gzip;q=0","gzip;q=1.1"}){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
        const auto wire=std::string("GET / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: ")+
            std::string(encoding)+"\r\n\r\n";
        if(!response.ready()||!write_request(pair.peer,wire))return refused(passed,__LINE__);
        for(unsigned n=0;n<64&&response.ready();++n){
            const auto step=response.step(scope);
            if(step==WebStep::blocked&&!wait_us(1000))return refused(passed,__LINE__);
        }
        const auto& result=read_wire(pair.peer);
        if(!terminal_clean(response)||response.end()!=WebLifecycleEnd::faulted||
           result.size||!result.eof||response.acknowledged())return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_NEGOTIATION_REFUSE %.*s no_eof=1 released=1 bytes=0\n",
            static_cast<int>(encoding.size()),encoding.data());
        ++passed;
    }
    // The request capacity is fixed. An incomplete header at exact
    // capacity is impossible; an exact valid header still requires EOF.
    for(bool complete:{false,true}){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
        std::string wire="HEAD / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: gzip";
        wire.append(256-wire.size()-(complete?4U:0U),' ');
        if(complete)wire.append("\r\n\r\n");
        if(wire.size()!=256||!response.ready()||!write_request(pair.peer,wire))
            return refused(passed,__LINE__);
        for(unsigned n=0;n<64&&response.ready();++n){
            const auto step=response.step(scope);
            if(step==WebStep::blocked){
                if(complete)break;
                if(!wait_us(1000))return refused(passed,__LINE__);
            }
        }
        if(complete){
            if(!response.intake_pending()||!no_bytes(pair.peer)||
               ::shutdown(pair.peer,SHUT_WR)!=0)return refused(passed,__LINE__);
            finish_request(response,scope);
        }
        const auto& result=read_wire(pair.peer);
        if(!terminal_clean(response)||response.end()!=(complete?WebLifecycleEnd::complete:WebLifecycleEnd::faulted)||
           !result.eof||result.text()!=(complete?std::string_view(header):std::string_view{})||
           response.acknowledged())return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_EXACT_CAPACITY complete=%u released=1 exact=1\n",complete?1U:0U);
        ++passed;
    }
    // An incomplete suffix can already be impossible below exact
    // capacity. Exercise CR/LF fragments and the immediately adjacent
    // exact-fit boundary with real write-open peers.
    for(std::size_t missing:{2U,3U,4U})for(bool fits:{false,true}){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
        std::string wire="HEAD / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: gzip";
        const std::size_t total=fits?256U:257U;
        wire.append(total-wire.size()-4U,' ');wire.append("\r\n\r\n");
        const auto prefix=std::string_view(wire).substr(0,total-missing);
        if(!response.ready()||!write_request(pair.peer,prefix))return refused(passed,__LINE__);
        if(fits){
            if(!progressed(response,scope)||!response.intake_pending()||!no_bytes(pair.peer)||
               !write_request(pair.peer,std::string_view(wire).substr(total-missing))||
               !progressed(response,scope)||!response.intake_pending()||!no_bytes(pair.peer)||
               ::shutdown(pair.peer,SHUT_WR)!=0)return refused(passed,__LINE__);
            finish_request(response,scope);
        }else{
            for(unsigned n=0;n<64&&response.ready();++n){
                const auto step=response.step(scope);
                if(step==WebStep::blocked&&!wait_us(1000))return refused(passed,__LINE__);
            }
            // No EOF was provided and the bound has not elapsed; a
            // terminal refusal here must follow the prefix decision.
            if(response.ready())return refused(passed,__LINE__);
        }
        const auto& result=read_wire(pair.peer);
        if(!terminal_clean(response)||response.end()!=(fits?WebLifecycleEnd::complete:WebLifecycleEnd::faulted)||
           !result.eof||result.text()!=(fits?std::string_view(header):std::string_view{})||
           response.acknowledged())return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_SUFFIX_CAPACITY missing=%zu fits=%u released=1 exact=1\n",
            missing,fits?1U:0U);
        ++passed;
    }
    // A one-byte-at-a-time valid canonical request, including CR/LF
    // boundaries, remains viable and cannot emit a response before EOF.
    {
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
        for(char ch:head_wire){
            if(!write_request(pair.peer,{&ch,1})||!progressed(response,scope)||
               !response.intake_pending()||!no_bytes(pair.peer))return refused(passed,__LINE__);
        }
        if(::shutdown(pair.peer,SHUT_WR)!=0)return refused(passed,__LINE__);
        finish_request(response,scope);const auto& wire=read_wire(pair.peer);
        if(!terminal_clean(response)||response.end()!=WebLifecycleEnd::complete||
           !wire.eof||wire.text()!=header)return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_PREFIX_REJECT invalid=4 fragmented=1 prior_eof_bytes=0\n");
        ++passed;
    }
    return passed;
}

// A real service owner owns the listener and exactly one connection.
// Bounded fixture polling drives the owner, never borrowed descriptors.
bool service_accept(LinuxPreviewService& service,WebTransferScope& scope) noexcept {
    for(unsigned i=0;i<64;++i){
        const auto r=service.advance();
        if(r.step==LinuxPreviewServiceStep::accepted){scope=r.scope;return true;}
        if(r.step!=LinuxPreviewServiceStep::waiting||!wait_us(1000))return false;
    }
    return false;
}
LinuxPreviewServiceObservation service_finish(LinuxPreviewService& service) noexcept {
    for(unsigned i=0;i<128;++i){
        const auto r=service.advance();
        if(r.step==LinuxPreviewServiceStep::finished||r.step==LinuxPreviewServiceStep::faulted||
           r.step==LinuxPreviewServiceStep::stopped)return r;
        if(r.step==LinuxPreviewServiceStep::waiting&&!wait_us(1000))break;
    }
    return {};
}
unsigned service_checks(SelectedRuntimeRoot& root,LinuxPreviewScopeAuthority& authority,
    std::string const& header) noexcept {
    constexpr WebTransferBudget budget{1000000,500000};
    constexpr std::string_view head="HEAD / HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
    unsigned passed{};
    {
        Approval approval{&root};LinuxPreviewService service(authority,budget,approval.port());
        LocalPeer a,b;WebTransferScope sa{},sb{};
        if(!service.open()||!connect_peer(a.fd,service.port())||!service_accept(service,sa)||
           !connect_peer(b.fd,service.port())||!write_request(b.fd,head)||::shutdown(b.fd,SHUT_WR)!=0)
            return refused(passed,__LINE__);
        const auto before=authority.high_water();
        if(service.advance().step!=LinuxPreviewServiceStep::waiting||
           authority.high_water()!=before||!no_bytes(a.fd)||!no_bytes(b.fd))
            return refused(passed,__LINE__);
        if(!write_request(a.fd,head)||::shutdown(a.fd,SHUT_WR)!=0)return refused(passed,__LINE__);
        auto ra=service_finish(service);const auto& wa=read_wire(a.fd);
        if(ra.step!=LinuxPreviewServiceStep::finished||ra.scope!=sa||ra.end!=WebLifecycleEnd::complete||
           ra.cleanup!=WebCleanup::released||!wa.eof||wa.text()!=header||service.active())
            return refused(passed,__LINE__);
        if(!service_accept(service,sb)||sa==sb||authority.high_water()!=before+1)return refused(passed,__LINE__);
        auto rb=service_finish(service);const auto& wb=read_wire(b.fd);
        if(rb.step!=LinuxPreviewServiceStep::finished||rb.scope!=sb||rb.end!=WebLifecycleEnd::complete||
           rb.cleanup!=WebCleanup::released||!wb.eof||wb.text()!=header||service.active())
            return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_SERVICE_SERIAL first=1 second=1 distinct=1 busy_no_accept=1\n");
        if(service.stop().step!=LinuxPreviewServiceStep::stopped||
           service.listener_cleanup()!=WebCleanup::released)return refused(passed,__LINE__);
        ++passed;
    }
    {
        Approval approval{&root};LinuxPreviewService service(authority,budget,approval.port());
        LocalPeer peer;WebTransferScope scope{};
        if(!connect_peer(peer.fd,service.port())||!service_accept(service,scope))return refused(passed,__LINE__);
        const auto closed=service.stop();const auto& wire=read_wire(peer.fd);
        if(closed.step!=LinuxPreviewServiceStep::stopped||closed.scope!=scope||
           closed.end!=WebLifecycleEnd::cancelled||closed.cleanup!=WebCleanup::released||
           wire.size||!wire.eof||service.open()||service.active()||
           service.listener_cleanup()!=WebCleanup::released||
           service.stop().step!=LinuxPreviewServiceStep::stopped||
           service.advance().step!=LinuxPreviewServiceStep::stopped)return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_SERVICE_STOP active_released=1 listener_released=1 bytes=0\n");
        ++passed;
    }
    for(bool active:{false,true}){
        Approval approval{&root};LinuxPreviewService service(authority,budget,approval.port());
        LocalPeer peer;WebTransferScope scope{};
        if(!service.open()||(active&&(!connect_peer(peer.fd,service.port())||
           !service_accept(service,scope))))return refused(passed,__LINE__);
        approval.allowed=false;
        auto stopped=service.advance();
        if(stopped.step!=LinuxPreviewServiceStep::stopped||service.open()||service.active()||
           service.listener_cleanup()!=WebCleanup::released)return refused(passed,__LINE__);
        if(active){
            const auto& wire=read_wire(peer.fd);
            if(stopped.scope!=scope||stopped.cleanup!=WebCleanup::released||wire.size||!wire.eof)
                return refused(passed,__LINE__);
        }
        std::fprintf(stderr,"THERMION_SDK_WEB_SERVICE_REVOKED active=%u listener_released=1\n",active?1U:0U);
        ++passed;
    }
    // Revocation can occur after the outer service admission succeeds,
    // during accepted handoff, pre-recv, or the post-recv observation.
    // A later positive callback must not reopen the retired listener.
    for(unsigned phase=0;phase<3;++phase){
        Approval approval{&root};LinuxPreviewService service(authority,budget,approval.port());
        LocalPeer peer;WebTransferScope scope{};
        if(!service.open()||!connect_peer(peer.fd,service.port())||
           (phase&&!service_accept(service,scope)))return refused(passed,__LINE__);
        const auto before=authority.high_water();
        approval.deny_at=approval.reads+(phase==2?3U:2U);
        const auto stopped=service.advance();
        const auto reads=approval.reads;
        approval.allowed=true;approval.deny_at=0;
        const auto& wire=read_wire(peer.fd);
        if(stopped.step!=LinuxPreviewServiceStep::stopped||!stopped.scope.connection||
           (phase&&stopped.scope!=scope)||stopped.cleanup!=WebCleanup::released||
           service.open()||service.active()||service.listener_cleanup()!=WebCleanup::released||
           reads==0||authority.high_water()!=before+(phase?0U:1U)||
           !wire.eof||wire.size||service.advance().step!=LinuxPreviewServiceStep::stopped||
           approval.reads!=reads)return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_INNER_DENIAL phase=%u stopped=1 released=1 bytes=0\n",phase);
        ++passed;
    }
    {
        Approval approval{&root,0,0,0,false};
        LinuxPreviewService denied(authority,budget,approval.port());
        if(denied.open()||denied.active()||denied.port()||denied.listener_cleanup()!=WebCleanup::unbound||
           denied.advance().step!=LinuxPreviewServiceStep::faulted)return refused(passed,__LINE__);
        ++passed;
    }
    {
        LinuxPreviewScopeAuthority exhausted(std::numeric_limits<std::uint64_t>::max());
        Approval approval{&root};LinuxPreviewService service(exhausted,budget,approval.port());
        if(service.open()||service.active()||service.port()||approval.reads||
           service.listener_cleanup()!=WebCleanup::unbound||
           service.advance().step!=LinuxPreviewServiceStep::faulted)return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_SERVICE_EXHAUSTED retired=1 bytes=0\n");
        std::fprintf(stderr,"THERMION_SDK_WEB_EXHAUSTED_BEFORE_OPEN no_listener=1 reads=0\n");
        ++passed;
    }
    {
        // The final valid scope completes; an already-open idle service
        // sharing the authority must also retire without accepting.
        LinuxPreviewScopeAuthority last(std::numeric_limits<std::uint64_t>::max()-1);
        Approval approval{&root},idle_approval{&root};
        LinuxPreviewService service(last,budget,approval.port());
        LinuxPreviewService idle(last,budget,idle_approval.port());
        LocalPeer peer;WebTransferScope scope{};
        if(!service.open()||!idle.open()||!connect_peer(peer.fd,service.port())||
           !service_accept(service,scope)||scope.connection!=std::numeric_limits<std::uint64_t>::max()||
           scope.request!=scope.connection)return refused(passed,__LINE__);
        const auto reads=idle_approval.reads;
        if(idle.advance().step!=LinuxPreviewServiceStep::faulted||idle.open()||idle.active()||
           idle.listener_cleanup()!=WebCleanup::released||idle_approval.reads!=reads)
            return refused(passed,__LINE__);
        if(!write_request(peer.fd,head)||::shutdown(peer.fd,SHUT_WR)!=0)return refused(passed,__LINE__);
        const auto last_receipt=service_finish(service);
        const auto& wire=read_wire(peer.fd);
        if(last_receipt.step!=LinuxPreviewServiceStep::finished||last_receipt.scope!=scope||
           last_receipt.end!=WebLifecycleEnd::complete||last_receipt.cleanup!=WebCleanup::released||
           !wire.eof||wire.text()!=header||service.open()||service.active()||
           service.listener_cleanup()!=WebCleanup::released||
           service.advance().step!=LinuxPreviewServiceStep::faulted||
           last.high_water()!=std::numeric_limits<std::uint64_t>::max())return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_LAST_SCOPE complete=1 released=1 idle_retired=1 nowrap=1\n");
        ++passed;
    }
    return passed;
}

}
unsigned linux_web_preview_checks(SelectedRuntimeRoot& root) noexcept {
    if(!root.owner_available()||!root.inhibited()||!root.thermal_denial_observed())return refused(0,__LINE__);
    const auto get=root.local_web_preview(true,WebMethod::get,true,"gzip");
    const auto head=root.local_web_preview(true,WebMethod::head,false,{});
    if(get.status()!=200||head.status()!=200||!get.send_body()||head.send_body()||
       !get.content_length()||get.content_length()!=head.content_length())return refused(0,__LINE__);
    const auto header=expected_header(get.content_length());
    constexpr WebTransferBudget budget{1000000,500000};
    unsigned passed{};
    LinuxPreviewScopeAuthority authority(2000);
    for(bool body:{true,false}){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);

        const auto scope=pair.owner->scope();
        Approval approval{&root};
        std::optional<LinuxWebPreview> response;
        response.emplace(std::move(*pair.owner),budget,approval.port());
        const auto reads=approval.reads;
        // Wrong generation cannot cause I/O, admission reads or cleanup.
        response->cancel({scope.connection+10,scope.request});
        if(!response->ready()||pair.owner->valid()||response->step({scope.connection,2})!=WebStep::ignored||
           approval.reads!=reads||!no_bytes(pair.peer))return refused(passed,__LINE__);
        if(!start_request(*response,scope,pair.peer,body))return refused(passed,__LINE__);
        for(unsigned n=0;n<64&&response->ready();++n)(void)response->step(scope);
        const auto& wire=read_wire(pair.peer);
        if(!terminal_clean(*response)||response->end()!=WebLifecycleEnd::complete||
           response->acknowledged()!=(body?get.content_length():0)||
           !wire.eof||!wire.text().starts_with(header)||
           wire.size!=header.size()+(body?get.content_length():0))return refused(passed,__LINE__);
        if(body){
            for(std::size_t off=0;off<get.content_length();){
                const auto bytes=get.chunk(off,512);
                if(bytes.empty()||std::memcmp(wire.bytes.data()+header.size()+off,bytes.data(),bytes.size()))return refused(passed,__LINE__);
                off+=bytes.size();
            }
        }
        // A second listener/accepted owner may reuse the just released
        // OS descriptor. Stale operations and destruction must not affect it.
        IntakePair next(authority);if(!next.valid())return refused(passed,__LINE__);
        const auto fresh=next.owner->scope();
        LinuxWebPreview live(std::move(*next.owner),budget,approval.port());
        response->cancel(scope);
        const bool ignored=response->step(scope)==WebStep::ignored;
        response.reset();
        if(!ignored||!live.ready()||!no_bytes(next.peer))return refused(passed,__LINE__);
        if(!start_request(live,fresh,next.peer,false))return refused(passed,__LINE__);
        finish_request(live,fresh);
        const auto& next_wire=read_wire(next.peer);
        if(!terminal_clean(live)||live.end()!=WebLifecycleEnd::complete||
           !next_wire.eof||next_wire.text()!=header)return refused(passed,__LINE__);
        ++passed;
    }
    {
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root,0,0,0,false};
        LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
        const auto& wire=read_wire(pair.peer);
        if(pair.owner->valid()||!terminal_clean(response)||!wire.eof||wire.size)return refused(passed,__LINE__);
        ++passed;
    }
    {
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
        const auto reads=approval.reads;
        LinuxWebPreview duplicate(std::move(*pair.owner),budget,approval.port());
        if(!response.ready()||duplicate.ready()||approval.reads!=reads||!no_bytes(pair.peer))
            return refused(passed,__LINE__);
        response.cancel(scope);const auto& wire=read_wire(pair.peer);
        if(!terminal_clean(response)||!wire.eof||wire.size)return refused(passed,__LINE__);
        ++passed;
    }
    {
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),{1000000,100000},approval.port());
        if(!start_request(response,scope,pair.peer,true))return refused(passed,__LINE__);
        if(!wait_us(150000))return refused(passed,__LINE__);
        const auto retired=response.step(scope);
        const auto& wire=read_wire(pair.peer);
        if(retired!=WebStep::terminal||!terminal_clean(response)||response.acknowledged()||
           !wire.eof||wire.size||response.end()==WebLifecycleEnd::complete)return refused(passed,__LINE__);
        ++passed;
    }
    for(bool late:{true,false}){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        // After real intake: step, pre-send, post-send are three fresh reads.
        Approval approval{&root};
        const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),{250000,250000},approval.port());
        if(!start_request(response,scope,pair.peer,true))return refused(passed,__LINE__);
        const auto post=approval.reads+3;
        approval.delay_at=late?post:0;approval.deny_at=late?0:post;
        const auto step=response.step(scope);
        const auto reads=approval.reads;
        const auto& wire=read_wire(pair.peer);
        if(step!=WebStep::terminal||!terminal_clean(response)||reads!=post||
           response.end()!=WebLifecycleEnd::faulted||response.acknowledged()||
           !wire.eof||wire.text()!=header||response.step(scope)!=WebStep::ignored||
           approval.reads!=reads)return refused(passed,__LINE__);
        ++passed;
    }
    {
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        {
            LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
            if(!start_request(response,scope,pair.peer,true)||response.step(scope)!=WebStep::progressed)return refused(passed,__LINE__);
        }
        const auto& wire=read_wire(pair.peer);
        if(!wire.eof||wire.text()!=header)return refused(passed,__LINE__);
        ++passed;
    }
    // The shared transport starts idle at the original observation and
    // refreshes it only for positive body acknowledgement, at the step's
    // observation tick (not the later callback return). Exercise a write
    // that is accepted by POSIX but whose post-send approval crosses that
    // original idle cutoff. The late bytes may reach the peer; they must
    // never be credited. No header or late-body timestamp may renew idle.
    for(bool previous_body:{false,true}){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);

        Approval approval{&root};
        const auto scope=pair.owner->scope();
        constexpr WebTransferBudget idle_budget{3000000,500000};
        LinuxWebPreview response(std::move(*pair.owner),idle_budget,approval.port());
        if(!start_request(response,scope,pair.peer,true))return refused(passed,__LINE__);
        const auto reads_at_bind=approval.reads;
        if(!previous_body&&!wait_us(350000))return refused(passed,__LINE__);
        if(response.step(scope)!=WebStep::progressed||approval.reads!=reads_at_bind+3)return refused(passed,__LINE__);
        if(previous_body){
            approval.delay_at=reads_at_bind+6; // timely first body write; late callback still below idle
            if(response.step(scope)!=WebStep::progressed||response.acknowledged()!=512||
               approval.reads!=reads_at_bind+6)return refused(passed,__LINE__);
        }
        const auto credited=response.acknowledged();
        approval.delay_at=reads_at_bind+(previous_body?9U:6U);
        const auto result=response.step(scope);
        const auto& wire=read_wire(pair.peer);
        if(result!=WebStep::terminal||response.end()!=WebLifecycleEnd::faulted||
           !terminal_clean(response)||response.acknowledged()!=credited||
           approval.reads!=approval.delay_at||!wire.eof||
           !wire.text().starts_with(header)||wire.size!=header.size()+credited+512||
           response.step(scope)!=WebStep::ignored||approval.reads!=approval.delay_at)
            return refused(passed,__LINE__);
        ++passed;
    }
    // A genuine, timely positive body acknowledgement still renews idle:
    // cross the original idle window, not the new body-progress window.
    {
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),{3000000,500000},approval.port());
        if(!start_request(response,scope,pair.peer,true)||!wait_us(300000)||response.step(scope)!=WebStep::progressed||
           response.step(scope)!=WebStep::progressed||response.acknowledged()!=512||
           !wait_us(300000)||response.step(scope)!=WebStep::progressed||
           response.acknowledged()!=1024)return refused(passed,__LINE__);
        for(unsigned n=0;n<64&&response.ready();++n)(void)response.step(scope);
        const auto& wire=read_wire(pair.peer);
        if(response.end()!=WebLifecycleEnd::complete||!terminal_clean(response)||
           response.acknowledged()!=get.content_length()||!wire.eof||
           !wire.text().starts_with(header)||wire.size!=header.size()+get.content_length())
            return refused(passed,__LINE__);
        ++passed;
    }
    for(bool lifetime:{true,false}){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        if(!wait_us(150000))return refused(passed,__LINE__);
        LinuxWebPreview response(std::move(*pair.owner),
            lifetime?WebTransferBudget{100000,1000000}:WebTransferBudget{1000000,100000},
            approval.port());
        finish_request(response,scope);
        const auto& wire=read_wire(pair.peer);
        std::fprintf(stderr,"THERMION_SDK_WEB_EMPTY_HANDOFF lifetime=%u bytes=%zu reads=%u\n",
            lifetime?1U:0U,wire.size,approval.reads);
        if(!terminal_clean(response)||response.end()!=WebLifecycleEnd::faulted||
           pair.owner->valid()||approval.reads||wire.size||!wire.eof)return refused(passed,__LINE__);
        ++passed;
    }
    for(bool eof:{false,true}){
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
        if(!response.intake_pending())return refused(passed,__LINE__);
        if(eof){
            if(::shutdown(pair.peer,SHUT_WR)!=0)return refused(passed,__LINE__);
            finish_request(response,scope);
            if(response.end()!=WebLifecycleEnd::faulted)return refused(passed,__LINE__);
        }else{
            for(unsigned i=0;i<8;++i)
                if(response.step(scope)!=WebStep::blocked||!response.intake_pending()||!no_bytes(pair.peer))
                    return refused(passed,__LINE__);
            response.cancel(scope);
            if(response.end()!=WebLifecycleEnd::cancelled)return refused(passed,__LINE__);
        }
        const auto& wire=read_wire(pair.peer);
        std::fprintf(stderr,"THERMION_SDK_WEB_NO_REQUEST eof=%u bytes=%zu released=%u\n",
            eof?1U:0U,wire.size,terminal_clean(response)?1U:0U);
        if(!terminal_clean(response)||!wire.eof||wire.size||response.acknowledged())
            return refused(passed,__LINE__);
        ++passed;
    }
    const auto intake=intake_checks(root,get,header,authority);
    passed+=intake;
    if(intake!=37)return refused(passed,__LINE__);
    const auto services=service_checks(root,authority,header);
    passed+=services;
    if(services!=10)return refused(passed,__LINE__);
    {
        IntakePair pair(authority);if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const auto scope=pair.owner->scope();
        LinuxWebPreview response(std::move(*pair.owner),budget,approval.port());
        if(!start_request(response,scope,pair.peer,true)||response.step(scope)!=WebStep::progressed)return refused(passed,__LINE__);
        root.close(); // actual selected-root retirement, not a forged admission
        const auto step=response.step(scope);const auto& wire=read_wire(pair.peer);
        if(step!=WebStep::terminal||root.owner_available()||!terminal_clean(response)||
           response.end()==WebLifecycleEnd::complete||response.acknowledged()||
           !wire.eof||wire.text()!=header)return refused(passed,__LINE__);
        ++passed;
    }
    return passed;
}

unsigned linux_web_preview_owner_checks(SelectedRuntimeRoot& root,LinuxPreviewOwnerPort port,
    LinuxPreviewOwnerSignalPort signal,LinuxPreviewOwnerSignal terminal,bool normal) noexcept {
    using Step=LinuxPreviewServiceStep;
    using Turn=LinuxPreviewOwnerTurn;
    const auto get=root.local_web_preview(true,WebMethod::get,true,"gzip");
    if(get.status()!=200||!root.owner_available()||!root.inhibited()||
       !root.thermal_denial_observed()||!signal.post)return refused(0,__LINE__);
    const auto header=expected_header(get.content_length());
    constexpr std::string_view head="HEAD / HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
    LinuxPreviewScopeAuthority authority;
    LinuxPreviewOwnerRuntime runtime(authority,{1000000,500000},port);
    if(!runtime.open())return refused(0,__LINE__);
    unsigned passed{};
    const auto accept=[&](WebTransferScope& scope) noexcept{
        for(unsigned i=0;i<128;++i){
            const auto observed=runtime.advance();
            if(observed.owner==Turn::priority)continue;
            if(observed.owner!=Turn::idle)return false;
            if(observed.web.step==Step::accepted){scope=observed.web.scope;return true;}
            if(observed.web.step!=Step::waiting||!wait_us(1000))return false;
        }
        return false;
    };
    if(normal){
        LocalPeer peer;WebTransferScope scope{};
        if(!connect_peer(peer.fd,runtime.port())||!signal.post(signal.context,LinuxPreviewOwnerSignal::work))
            return refused(passed,__LINE__);
        // Even with a real queued connection, local work gets the whole turn.
        const auto priority=runtime.advance();
        if(priority.owner!=Turn::priority||priority.web.step!=Step::waiting||
           runtime.active()||authority.high_water()||!no_bytes(peer.fd))return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_OWNER_PRIORITY no_accept=1 bytes=0\n");
        ++passed;
        if(!accept(scope)||!write_request(peer.fd,head)||::shutdown(peer.fd,SHUT_WR)!=0)
            return refused(passed,__LINE__);
        LinuxPreviewOwnerObservation finished{};
        for(unsigned i=0;i<128;++i){
            finished=runtime.advance();
            if(finished.owner==Turn::priority)continue;
            if(finished.owner!=Turn::idle)return refused(passed,__LINE__);
            if(finished.web.step==Step::finished)break;
            if(finished.web.step==Step::waiting&&!wait_us(1000))return refused(passed,__LINE__);
        }
        const auto& wire=read_wire(peer.fd);
        if(finished.web.step!=Step::finished||finished.web.scope!=scope||
           finished.web.end!=WebLifecycleEnd::complete||finished.web.cleanup!=WebCleanup::released||
           !wire.eof||wire.text()!=header||runtime.active())return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_OWNER_PROGRESS complete=1 released=1\n");
        ++passed;
    }
    // The selected owner is busy with actual local work, not STOP. A
    // separate trusted local approval may nevertheless be withdrawn.
    // A priority turn must release the web owner without an accept/read/write.
    if(normal)for(bool active:{false,true}){
        struct Gate {
            LinuxPreviewOwnerPort upstream;
            bool allow{true};
            unsigned reads{};
        } gate{port};
        const LinuxPreviewOwnerPort gated{&gate,[](void* opaque) noexcept {
            auto& g=*static_cast<Gate*>(opaque);
            return g.upstream.dispatch(g.upstream.context);
        },[](void* opaque) noexcept {
            auto& g=*static_cast<Gate*>(opaque);
            ++g.reads;
            return g.allow&&g.upstream.admit(g.upstream.context);
        }};
        LinuxPreviewScopeAuthority scopes;
        LinuxPreviewOwnerRuntime guarded(scopes,{1000000,500000},gated);
        LocalPeer peer;WebTransferScope scope{};
        if(!guarded.open())return refused(passed,__LINE__);
        if(active){
            if(!connect_peer(peer.fd,guarded.port()))return refused(passed,__LINE__);
            for(unsigned n=0;n<128;++n){
                const auto o=guarded.advance();
                if(o.web.step==Step::accepted){scope=o.web.scope;break;}
                if(o.web.step!=Step::waiting||!wait_us(1000))return refused(passed,__LINE__);
            }
            if(!scope.connection||!guarded.active()||!no_bytes(peer.fd))return refused(passed,__LINE__);
        }
        const auto before=gate.reads;
        const auto high=scopes.high_water();
        gate.allow=false;
        if(!signal.post(signal.context,LinuxPreviewOwnerSignal::work))return refused(passed,__LINE__);
        const auto denied=guarded.advance();
        std::fprintf(stderr,"THERMION_SDK_WEB_PRIORITY_DENY active=%u stopped=%u listener_released=%u reads=%u\n",
            active?1U:0U,denied.web.step==Step::stopped?1U:0U,
            guarded.listener_cleanup()==WebCleanup::released?1U:0U,gate.reads-before);
        if(denied.owner!=Turn::priority||denied.web.step!=Step::stopped||
           gate.reads!=before+1||scopes.high_water()!=high||guarded.open()||guarded.active()||
           guarded.listener_cleanup()!=WebCleanup::released)return refused(passed,__LINE__);
        if(active){
            const auto& wire=read_wire(peer.fd);
            if(denied.web.scope!=scope||denied.web.end!=WebLifecycleEnd::cancelled||
               denied.web.cleanup!=WebCleanup::released||!wire.eof||wire.size)
                return refused(passed,__LINE__);
        }
        // Restoring admission does not resurrect the released listener,
        // and another priority turn cannot misreport waiting or reread it.
        gate.allow=true;
        if(!signal.post(signal.context,LinuxPreviewOwnerSignal::work))return refused(passed,__LINE__);
        const auto repeat=guarded.advance();
        if(repeat.owner!=Turn::priority||repeat.web.step!=Step::stopped||
           gate.reads!=before+1||guarded.open()||guarded.active()||scopes.high_water()!=high)
            return refused(passed,__LINE__);
        ++passed;
    }
    // On a real work notification, a healthy active request must receive
    // no progress. Its original deadline must nevertheless retire it on
    // a later priority turn, without allowing a queued connection through.
    if(normal)for(bool lifetime:{true,false})for(bool responding:{false,true}){
        constexpr std::string_view get_request="GET / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: gzip\r\n\r\n";
        LinuxPreviewScopeAuthority scopes;
        LinuxPreviewOwnerRuntime guarded(scopes,lifetime?
            WebTransferBudget{500000,3000000}:WebTransferBudget{3000000,500000},port);
        LocalPeer peer;WebTransferScope scope{};
        const auto accept_one=[&](WebTransferScope& out) noexcept {
            for(unsigned n=0;n<128;++n){
                const auto o=guarded.advance();
                if(o.owner!=Turn::idle)return false;
                if(o.web.step==Step::accepted){out=o.web.scope;return true;}
                if(o.web.step!=Step::waiting||!wait_us(1000))return false;
            }
            return false;
        };
        if(!guarded.open()||!connect_peer(peer.fd,guarded.port())||!accept_one(scope))
            return refused(passed,__LINE__);
        if(responding){
            if(!write_request(peer.fd,get_request)||::shutdown(peer.fd,SHUT_WR)!=0)
                return refused(passed,__LINE__);
            bool header_seen{};
            for(unsigned n=0;n<128;++n){
                const auto o=guarded.advance();
                if(o.owner!=Turn::idle||!guarded.active()||
                   (o.web.step!=Step::progressed&&o.web.step!=Step::waiting))
                    return refused(passed,__LINE__);
                char byte{};
                const auto peek=::recv(peer.fd,&byte,1,MSG_PEEK|MSG_DONTWAIT);
                if(peek==1){header_seen=true;break;}
                if(peek<0&&errno!=EAGAIN&&errno!=EWOULDBLOCK&&errno!=EINTR)
                    return refused(passed,__LINE__);
                if(!wait_us(1000))return refused(passed,__LINE__);
            }
            if(!header_seen)return refused(passed,__LINE__);
        }
        if(!signal.post(signal.context,LinuxPreviewOwnerSignal::work))return refused(passed,__LINE__);
        const auto healthy=guarded.advance();
        if(healthy.owner!=Turn::priority||healthy.web.step!=Step::waiting||
           !guarded.active()||scopes.high_water()!=1)return refused(passed,__LINE__);
        if(!wait_us(650000)||!signal.post(signal.context,LinuxPreviewOwnerSignal::work))
            return refused(passed,__LINE__);
        const auto expired=guarded.advance();
        std::fprintf(stderr,"THERMION_SDK_WEB_PRIORITY_EXPIRE lifetime=%u response=%u released=%u active=%u\n",
            lifetime?1U:0U,responding?1U:0U,
            expired.web.cleanup==WebCleanup::released?1U:0U,guarded.active()?1U:0U);
        if(expired.owner!=Turn::priority||expired.web.step!=Step::finished||
           expired.web.scope!=scope||expired.web.cleanup!=WebCleanup::released||
           expired.web.end!=(responding?WebLifecycleEnd::cancelled:WebLifecycleEnd::faulted)||
           expired.web.acknowledged||guarded.active()||!guarded.open()||scopes.high_water()!=1)
            return refused(passed,__LINE__);
        const auto& wire=read_wire(peer.fd);
        if(!wire.eof||wire.text()!=(responding?std::string_view(header):std::string_view{}))
            return refused(passed,__LINE__);
        LocalPeer next;WebTransferScope next_scope{};
        if(!connect_peer(next.fd,guarded.port())||
           !signal.post(signal.context,LinuxPreviewOwnerSignal::work))return refused(passed,__LINE__);
        const auto again=guarded.advance();
        if(again.owner!=Turn::priority||again.web.step!=Step::waiting||
           guarded.active()||scopes.high_water()!=1||!no_bytes(next.fd)||
           !accept_one(next_scope)||scope==next_scope||scopes.high_water()!=2)
            return refused(passed,__LINE__);
        ++passed;
    }
    // A fully queued request and writable response must not consume a
    // polling interval on every turn. The short lifetime is deliberately
    // below the ordinary poll period. Actual local TCP, no fake readiness.
    if(normal){
        constexpr candidate::NetworkTick poll=1000000;
        constexpr std::string_view get_request="GET / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: gzip\r\n\r\n";
        LinuxPreviewScopeAuthority scopes;
        LinuxPreviewOwnerRuntime guarded(scopes,{500000,500000},port);
        LocalPeer peer;WebTransferScope scope{};
        if(!guarded.open()||!connect_peer(peer.fd,guarded.port()))return refused(passed,__LINE__);
        for(unsigned n=0;n<16;++n){
            const auto o=guarded.wait_advance(poll);
            if(o.owner==Turn::idle&&o.web.step==Step::accepted){scope=o.web.scope;break;}
            if(o.web.step!=Step::waiting)return refused(passed,__LINE__);
        }
        if(!scope.connection||!guarded.active()||!write_request(peer.fd,get_request)||
           ::shutdown(peer.fd,SHUT_WR)!=0||!signal.post(signal.context,LinuxPreviewOwnerSignal::work))
            return refused(passed,__LINE__);
        const auto priority=guarded.wait_advance(poll);
        if(priority.owner!=Turn::priority||priority.web.step!=Step::waiting||
           !guarded.active()||scopes.high_water()!=1||!no_bytes(peer.fd))return refused(passed,__LINE__);
        LinuxPreviewOwnerObservation finished{};
        for(unsigned n=0;n<64;++n){
            finished=guarded.wait_advance(poll);
            if(finished.web.step==Step::finished)break;
            if(finished.web.step!=Step::waiting&&finished.web.step!=Step::progressed)
                return refused(passed,__LINE__);
        }
        std::fprintf(stderr,"THERMION_SDK_WEB_READY_OUTCOME complete=%u credited=%zu\n",
            finished.web.end==WebLifecycleEnd::complete?1U:0U,finished.web.acknowledged);
        if(finished.web.step!=Step::finished||finished.web.scope!=scope||
           finished.web.end!=WebLifecycleEnd::complete||finished.web.cleanup!=WebCleanup::released||
           finished.web.acknowledged!=get.content_length()||guarded.active()||!guarded.open()||
           scopes.high_water()!=1)return refused(passed,__LINE__);
        const auto& wire=read_wire(peer.fd);
        if(!wire.eof||!wire.text().starts_with(header)||wire.size!=header.size()+get.content_length())
            return refused(passed,__LINE__);
        // Compare all compressed representation bytes, not just the size.
        for(std::size_t offset=0;offset<get.content_length();){
            const auto chunk=get.chunk(offset,512);
            if(chunk.empty()||std::memcmp(wire.bytes.data()+header.size()+offset,chunk.data(),chunk.size())!=0)
                return refused(passed,__LINE__);
            offset+=chunk.size();
        }
        std::fprintf(stderr,"THERMION_SDK_WEB_READY_COMPLETE priority=1 exact_wire=1 released=1\n");
        ++passed;
    }
    // The finite local wake is merged by the trusted SDK wait adapter,
    // not posted as a synthetic work/STOP notification. Observe the exact
    // requested bound and retain the original accepted epoch on every turn.
    if(normal)for(bool lifetime:{true,false}){
        struct WaitGate {
            LinuxPreviewOwnerPort upstream;
            candidate::NetworkTick requested{};
            unsigned waits{};
        } gate{port};
        const LinuxPreviewOwnerPort bounded{&gate,[](void* opaque) noexcept {
            auto& g=*static_cast<WaitGate*>(opaque);
            return g.upstream.dispatch(g.upstream.context);
        },[](void* opaque) noexcept {
            auto& g=*static_cast<WaitGate*>(opaque);
            return g.upstream.admit(g.upstream.context);
        },[](void* opaque,candidate::NetworkTick wake) noexcept {
            auto& g=*static_cast<WaitGate*>(opaque);
            g.requested=wake;++g.waits;
            return g.upstream.wait_until(g.upstream.context,wake);
        }};
        if(!port.wait_until)return refused(passed,__LINE__);
        LinuxPreviewScopeAuthority scopes;
        constexpr candidate::NetworkTick short_budget=200000,poll=20000;
        LinuxPreviewOwnerRuntime guarded(scopes,lifetime?
            WebTransferBudget{short_budget,1000000}:WebTransferBudget{1000000,short_budget},bounded);
        LocalPeer peer;WebTransferScope scope{};
        if(!guarded.open())return refused(passed,__LINE__);
        const auto empty_before=platform_monotonic_tick();
        const auto empty=guarded.wait_advance(poll);
        const auto empty_after=platform_monotonic_tick();
        if(!empty_before||!empty_after||empty.web.step!=Step::waiting||guarded.active()||
           scopes.high_water()||gate.requested<*empty_before+poll||gate.requested>*empty_after+poll||
           !connect_peer(peer.fd,guarded.port()))return refused(passed,__LINE__);
        std::optional<candidate::NetworkTick> accepted_before{},accepted_after{};
        for(unsigned n=0;n<16;++n){
            accepted_before=platform_monotonic_tick();
            const auto o=guarded.wait_advance(poll);
            accepted_after=platform_monotonic_tick();
            if(!accepted_before||!accepted_after||gate.requested<*accepted_before)
                return refused(passed,__LINE__);
            if(o.owner==Turn::idle&&o.web.step==Step::accepted){
                if(gate.requested>=*accepted_before+poll||gate.requested>*accepted_after)
                    return refused(passed,__LINE__);
                scope=o.web.scope;break;
            }
            if(o.web.step!=Step::waiting)return refused(passed,__LINE__);
        }
        if(!scope.connection||!guarded.active()||scopes.high_water()!=1||!gate.waits||!no_bytes(peer.fd))
            return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_READY_HINT empty_wait=1 queued_prompt=1\n");
        // A pending trusted notification must win even with a finite wake.
        if(!signal.post(signal.context,LinuxPreviewOwnerSignal::work))return refused(passed,__LINE__);
        const auto priority=guarded.wait_advance(1000000);
        const auto deadline=gate.requested;
        if(priority.owner!=Turn::priority||priority.web.step!=Step::waiting||!guarded.active()||
           deadline<*accepted_before+short_budget||deadline>*accepted_after+short_budget||
           !no_bytes(peer.fd))return refused(passed,__LINE__);
        LinuxPreviewOwnerObservation expired{};
        for(unsigned n=0;n<16;++n){
            expired=guarded.wait_advance(1000000);
            if(gate.requested!=deadline)return refused(passed,__LINE__);
            if(expired.web.step==Step::finished)break;
            if(expired.web.step!=Step::waiting)return refused(passed,__LINE__);
        }
        const auto after=platform_monotonic_tick();
        const auto& wire=read_wire(peer.fd);
        if(!after||*after<deadline||expired.web.step!=Step::finished||expired.web.scope!=scope||
           expired.web.end!=WebLifecycleEnd::faulted||expired.web.cleanup!=WebCleanup::released||
           expired.web.acknowledged||guarded.active()||!guarded.open()||scopes.high_water()!=1||
           !wire.eof||wire.size)return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_WAIT_BOUND lifetime=%u finite=1 exact=1 priority=1 released=1 bytes=0\n",
            lifetime?1U:0U);
        ++passed;
    }
    // A sibling can consume the final generation while an idle runtime
    // still owns a listener. The known permanent cutoff must not defer
    // retirement for the caller's poll interval, with or without work.
    if(normal)for(bool priority:{false,true}){
        struct ExhaustionGate {
            LinuxPreviewOwnerPort upstream;
            candidate::NetworkTick requested{};
            unsigned waits{},reads{};
        } gate{port};
        const LinuxPreviewOwnerPort bounded{&gate,[](void* opaque) noexcept {
            auto& g=*static_cast<ExhaustionGate*>(opaque);
            return g.upstream.dispatch(g.upstream.context);
        },[](void* opaque) noexcept {
            auto& g=*static_cast<ExhaustionGate*>(opaque);
            ++g.reads;
            return g.upstream.admit(g.upstream.context);
        },[](void* opaque,candidate::NetworkTick wake) noexcept {
            auto& g=*static_cast<ExhaustionGate*>(opaque);
            g.requested=wake;++g.waits;
            return g.upstream.wait_until(g.upstream.context,wake);
        }};
        if(!port.wait_until)return refused(passed,__LINE__);
        constexpr auto last=std::numeric_limits<std::uint64_t>::max();
        constexpr candidate::NetworkTick poll=1000000;
        LinuxPreviewScopeAuthority scopes(last-1);
        LinuxPreviewOwnerRuntime idle(scopes,{1000000,500000},bounded);
        Approval approval{&root};
        LinuxPreviewService consumer(scopes,{1000000,500000},approval.port());
        LocalPeer peer;WebTransferScope scope{};
        if(!idle.open()||!consumer.open()||!connect_peer(peer.fd,consumer.port())||
           !service_accept(consumer,scope)||scope.connection!=last||scope.request!=last||
           scopes.high_water()!=last||!consumer.active()||!no_bytes(peer.fd))
            return refused(passed,__LINE__);
        const auto reads=gate.reads;
        if(priority&&!signal.post(signal.context,LinuxPreviewOwnerSignal::work))
            return refused(passed,__LINE__);
        const auto before=platform_monotonic_tick();
        const auto retired=idle.wait_advance(poll);
        const auto after=platform_monotonic_tick();
        if(!before||!after||gate.waits!=1||gate.requested<*before||
           gate.requested>*after||gate.requested>=*before+poll||
           retired.owner!=(priority?Turn::priority:Turn::idle)||
           retired.web.step!=Step::faulted||idle.open()||idle.active()||
           idle.listener_cleanup()!=WebCleanup::released||gate.reads!=reads||
           scopes.high_water()!=last||!consumer.active()||!no_bytes(peer.fd))
            return refused(passed,__LINE__);
        if(!write_request(peer.fd,head)||::shutdown(peer.fd,SHUT_WR)!=0)
            return refused(passed,__LINE__);
        const auto finished=service_finish(consumer);
        const auto& wire=read_wire(peer.fd);
        if(finished.step!=Step::finished||finished.scope!=scope||
           finished.end!=WebLifecycleEnd::complete||finished.cleanup!=WebCleanup::released||
           !wire.eof||wire.text()!=header||consumer.open()||consumer.active()||
           consumer.listener_cleanup()!=WebCleanup::released||scopes.high_water()!=last)
            return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_EXHAUSTED_WAKE priority=%u immediate=1 released=1 last_completed=1\n",
            priority?1U:0U);
        ++passed;
    }
    if(normal){
        LinuxPreviewScopeAuthority scopes;
        LinuxPreviewOwnerRuntime guarded(scopes,{1000000,500000},port);
        if(!guarded.open()||!signal.post(signal.context,LinuxPreviewOwnerSignal::work))
            return refused(passed,__LINE__);
        const auto invalid=guarded.wait_advance(0);
        if(invalid.owner!=Turn::priority||invalid.web.step!=Step::faulted||
           guarded.open()||guarded.active()||scopes.high_water()||
           guarded.listener_cleanup()!=WebCleanup::released)return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_WAIT_INVALID retired=1 no_accept=1\n");
        ++passed;
    }
    {
        LocalPeer peer;WebTransferScope scope{};
        if(!connect_peer(peer.fd,runtime.port())||!accept(scope)||
           ::shutdown(peer.fd,SHUT_WR)!=0||!signal.post(signal.context,terminal))return refused(passed,__LINE__);
        // Terminal input must be acted on before the pending web turn.
        const auto stop=runtime.wait_advance(1000000);
        const bool ordinary_stop=terminal==LinuxPreviewOwnerSignal::stop;
        const auto& wire=read_wire(peer.fd);
        if(stop.owner!=(ordinary_stop?Turn::stop:Turn::retired)||stop.web.step!=Step::stopped||
           stop.web.scope!=scope||stop.web.end!=WebLifecycleEnd::cancelled||
           stop.web.cleanup!=WebCleanup::released||runtime.open()||runtime.active()||
           runtime.listener_cleanup()!=WebCleanup::released||!wire.eof||wire.size||
           root.owner_available()!=ordinary_stop||!root.inhibited())return refused(passed,__LINE__);
        std::fprintf(stderr,"THERMION_SDK_WEB_OWNER_RETIRE signal=%u listener_released=1 active_released=1 bytes=0\n",
            static_cast<unsigned>(terminal));
        ++passed;
    }
    return passed;
}
}
