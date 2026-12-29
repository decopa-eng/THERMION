#include "linux_web_preview_checks.hpp"
#include "linux_web_preview.hpp"
#include "selected_runtime.hpp"
#include <arpa/inet.h>
#include <array>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <string>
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
