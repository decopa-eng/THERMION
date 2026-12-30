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
struct Pair {
    int peer{-1},owner{-1};
    Pair() noexcept {
        const int listener=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
        if(listener<0)return;
        sockaddr_in addr{};
        addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        socklen_t len=sizeof(addr);
        if(::bind(listener,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))==0&&
           ::listen(listener,1)==0&&::getsockname(listener,reinterpret_cast<sockaddr*>(&addr),&len)==0&&
           len==sizeof(addr)){
            peer=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
            if(peer>=0){
                const auto connected=::connect(peer,reinterpret_cast<sockaddr*>(&addr),sizeof(addr));
                if(connected==0||errno==EINTR){
                    // Bounded fixture-only wait, no new connect attempt.
                    for(unsigned attempt=0;attempt<64;++attempt){
                        pollfd ready{listener,POLLIN,0};
                        const auto observed=::poll(&ready,1,20);
                        if(observed<0&&errno!=EINTR)break;
                        if(observed<=0)continue;
                        owner=::accept(listener,nullptr,nullptr);
                        if(owner>=0||errno!=EINTR)break;
                    }
                }
            }
        }
        (void)::close(listener);
    }
    ~Pair(){if(peer>=0)(void)::close(peer);if(owner>=0)(void)::close(owner);}
    Pair(Pair const&)=delete;
    Pair& operator=(Pair const&)=delete;
    [[nodiscard]] bool valid() const noexcept{return peer>=0&&owner>=0;}
};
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
        if(accepted)return accepted;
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
static_assert(!std::is_constructible_v<LinuxWebPreview,LinuxPreviewAccepted&&,WebTransferScope,WebTransferBudget,LinuxPreviewAdmission>);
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
    std::array<char,2048> bytes{};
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
bool closed_fd(int fd) noexcept {return ::fcntl(fd,F_GETFD)==-1&&errno==EBADF;}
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
// Actual selected-root admission, real TCP request bytes, one unique scope
// and one descriptor owner. No external listener or real credential.
unsigned intake_checks(SelectedRuntimeRoot& root,WebPreviewPlan const& get,
    std::string const& header) noexcept {
    constexpr WebTransferBudget budget{1000000,500000};
    constexpr std::string_view get_wire="GET / HTTP/1.1\r\nHost: thermion.local\r\nAccept-Encoding: gzip\r\n\r\n";
    constexpr std::string_view head_wire="HEAD / HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
    unsigned passed{};
    LinuxPreviewScopeAuthority authority(1000);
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
        if(!listener.valid()||!listener.port()||listener.accept_once(authority)||
           authority.high_water()!=before)return refused(passed,__LINE__);
        listener.close();listener.close();
        if(listener.valid()||listener.port()||listener.accept_once(authority)||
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
        IntakePair exhausted(last);
        if(exhausted.valid()||exhausted.peer<0||last.high_water()!=
           std::numeric_limits<std::uint64_t>::max())return refused(passed,__LINE__);
        const auto& result=read_wire(exhausted.peer);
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
        const bool ignored=!stale.accept_once(authority);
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
    for(bool body:{true,false}){
        Pair pair;if(!pair.valid())return refused(passed,__LINE__);
        const int fd=pair.owner;
        const WebTransferScope scope{body?1U:2U,1};
        Approval approval{&root};
        std::optional<LinuxWebPreview> response;
        response.emplace(pair.owner,scope,budget,body?get:head,approval.port());
        const auto reads=approval.reads;
        // Wrong generation cannot cause I/O, admission reads or cleanup.
        response->cancel({scope.connection+10,scope.request});
        if(!response->ready()||pair.owner!=-1||response->step({scope.connection,2})!=WebStep::ignored||
           approval.reads!=reads||!no_bytes(pair.peer))return refused(passed,__LINE__);
        for(unsigned n=0;n<16&&response->ready();++n)(void)response->step(scope);
        const auto& wire=read_wire(pair.peer);
        if(!terminal_clean(*response)||response->end()!=WebLifecycleEnd::complete||
           response->acknowledged()!=(body?get.content_length():0)||!closed_fd(fd)||
           !wire.eof||!wire.text().starts_with(header)||
           wire.size!=header.size()+(body?get.content_length():0))return refused(passed,__LINE__);
        if(body){
            for(std::size_t off=0;off<get.content_length();){
                const auto bytes=get.chunk(off,512);
                if(bytes.empty()||std::memcmp(wire.bytes.data()+header.size()+off,bytes.data(),bytes.size()))return refused(passed,__LINE__);
                off+=bytes.size();
            }
        }
        // Deliberately reoccupy the released descriptor; stale operations
        // must not touch it. No descriptor-derived generation lookup.
        int other[2]{-1,-1};
        if(::socketpair(AF_UNIX,SOCK_STREAM,0,other)!=0)return refused(passed,__LINE__);
        int reused=-1;
        if(other[0]==fd||other[1]==fd)reused=fd;
        else reused=::fcntl(other[0],F_DUPFD,fd);
        response->cancel(scope);
        const bool ignored=response->step(scope)==WebStep::ignored;
        response.reset(); // destructor must also leave the new descriptor live
        const bool stale_ok=reused==fd&&ignored&&::fcntl(reused,F_GETFD)>=0;
        if(reused>=0&&reused!=other[0]&&reused!=other[1])(void)::close(reused);
        (void)::close(other[0]);(void)::close(other[1]);
        if(!stale_ok)return refused(passed,__LINE__);
        ++passed;
    }
    {
        Pair pair;if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root,0,0,0,false};const int fd=pair.owner;
        LinuxWebPreview response(pair.owner,{3,1},budget,get,approval.port());
        const auto& wire=read_wire(pair.peer);
        if(pair.owner!=-1||!terminal_clean(response)||!closed_fd(fd)||!wire.eof||wire.size)return refused(passed,__LINE__);
        ++passed;
    }
    {
        int other[2]{-1,-1};if(::socketpair(AF_UNIX,SOCK_STREAM,0,other)!=0)return refused(passed,__LINE__);
        const int fd=other[0];Approval approval{&root};
        LinuxWebPreview response(other[0],{4,1},budget,get,approval.port());
        const auto& wire=read_wire(other[1]);(void)::close(other[1]);
        if(other[0]!=-1||!terminal_clean(response)||approval.reads||!closed_fd(fd)||!wire.eof||wire.size)return refused(passed,__LINE__);
        ++passed;
    }
    {
        Pair pair;if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const WebTransferScope scope{5,1};
        LinuxWebPreview response(pair.owner,scope,{1000000,100000},get,approval.port());
        if(!response.ready())return refused(passed,__LINE__);
        if(!wait_us(150000))return refused(passed,__LINE__);
        const auto retired=response.step(scope);
        const auto& wire=read_wire(pair.peer);
        if(retired!=WebStep::terminal||!terminal_clean(response)||response.acknowledged()||
           !wire.eof||wire.size||response.end()==WebLifecycleEnd::complete)return refused(passed,__LINE__);
        ++passed;
    }
    for(bool late:{true,false}){
        Pair pair;if(!pair.valid())return refused(passed,__LINE__);
        // Admission read 1=constructor, 2=step, 3=pre-send, 4=post-send.
        Approval approval{&root,0,late?4U:0U,late?0U:4U};
        const WebTransferScope scope{late?6U:7U,1};
        LinuxWebPreview response(pair.owner,scope,{250000,250000},get,approval.port());
        if(!response.ready())return refused(passed,__LINE__);
        const auto step=response.step(scope);
        const auto reads=approval.reads;
        const auto& wire=read_wire(pair.peer);
        if(step!=WebStep::terminal||!terminal_clean(response)||reads!=4||
           response.end()!=WebLifecycleEnd::faulted||response.acknowledged()||
           !wire.eof||wire.text()!=header||response.step(scope)!=WebStep::ignored||
           approval.reads!=reads)return refused(passed,__LINE__);
        ++passed;
    }
    {
        Pair pair;if(!pair.valid())return refused(passed,__LINE__);
        const int fd=pair.owner;Approval approval{&root};
        {
            LinuxWebPreview response(pair.owner,{8,1},budget,get,approval.port());
            if(!response.ready()||response.step({8,1})!=WebStep::progressed)return refused(passed,__LINE__);
        }
        const auto& wire=read_wire(pair.peer);
        if(!wire.eof||wire.text()!=header||!closed_fd(fd))return refused(passed,__LINE__);
        ++passed;
    }
    // The shared transport starts idle at the original observation and
    // refreshes it only for positive body acknowledgement, at the step's
    // observation tick (not the later callback return). Exercise a write
    // that is accepted by POSIX but whose post-send approval crosses that
    // original idle cutoff. The late bytes may reach the peer; they must
    // never be credited. No header or late-body timestamp may renew idle.
    for(bool previous_body:{false,true}){
        Pair pair;if(!pair.valid())return refused(passed,__LINE__);
        const int fd=pair.owner;
        Approval approval{&root};
        const WebTransferScope scope{previous_body?11U:10U,1};
        constexpr WebTransferBudget idle_budget{3000000,500000};
        LinuxWebPreview response(pair.owner,scope,idle_budget,get,approval.port());
        if(!response.ready())return refused(passed,__LINE__);
        if(!previous_body&&!wait_us(350000))return refused(passed,__LINE__);
        if(response.step(scope)!=WebStep::progressed||approval.reads!=4)return refused(passed,__LINE__);
        if(previous_body){
            approval.delay_at=7; // timely first body write; late callback still below idle
            if(response.step(scope)!=WebStep::progressed||response.acknowledged()!=512||
               approval.reads!=7)return refused(passed,__LINE__);
        }
        const auto credited=response.acknowledged();
        approval.delay_at=previous_body?10U:7U;
        const auto result=response.step(scope);
        const auto& wire=read_wire(pair.peer);
        if(result!=WebStep::terminal||response.end()!=WebLifecycleEnd::faulted||
           !terminal_clean(response)||response.acknowledged()!=credited||
           approval.reads!=approval.delay_at||!closed_fd(fd)||!wire.eof||
           !wire.text().starts_with(header)||wire.size!=header.size()+credited+512||
           response.step(scope)!=WebStep::ignored||approval.reads!=approval.delay_at)
            return refused(passed,__LINE__);
        ++passed;
    }
    // A genuine, timely positive body acknowledgement still renews idle:
    // cross the original idle window, not the new body-progress window.
    {
        Pair pair;if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const WebTransferScope scope{12,1};
        LinuxWebPreview response(pair.owner,scope,{3000000,500000},get,approval.port());
        if(!response.ready()||!wait_us(300000)||response.step(scope)!=WebStep::progressed||
           response.step(scope)!=WebStep::progressed||response.acknowledged()!=512||
           !wait_us(300000)||response.step(scope)!=WebStep::progressed||
           response.acknowledged()!=1024)return refused(passed,__LINE__);
        for(unsigned n=0;n<16&&response.ready();++n)(void)response.step(scope);
        const auto& wire=read_wire(pair.peer);
        if(response.end()!=WebLifecycleEnd::complete||!terminal_clean(response)||
           response.acknowledged()!=get.content_length()||!wire.eof||
           !wire.text().starts_with(header)||wire.size!=header.size()+get.content_length())
            return refused(passed,__LINE__);
        ++passed;
    }
    const auto intake=intake_checks(root,get,header);
    passed+=intake;
    if(intake!=20)return refused(passed,__LINE__);
    {
        Pair pair;if(!pair.valid())return refused(passed,__LINE__);
        Approval approval{&root};const WebTransferScope scope{9,1};
        LinuxWebPreview response(pair.owner,scope,budget,get,approval.port());
        if(!response.ready()||response.step(scope)!=WebStep::progressed)return refused(passed,__LINE__);
        root.close(); // actual selected-root retirement, not a forged admission
        const auto step=response.step(scope);const auto& wire=read_wire(pair.peer);
        if(step!=WebStep::terminal||root.owner_available()||!terminal_clean(response)||
           response.end()==WebLifecycleEnd::complete||response.acknowledged()||
           !wire.eof||wire.text()!=header)return refused(passed,__LINE__);
        ++passed;
    }
    return passed;
}
}
