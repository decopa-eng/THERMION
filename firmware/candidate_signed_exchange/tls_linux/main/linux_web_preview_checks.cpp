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
#include <unistd.h>
namespace thm::qualification {
namespace {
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
            if(peer>=0&&::connect(peer,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))==0)
                owner=::accept(listener,nullptr,nullptr);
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
                (void)::usleep(300000);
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
    for(unsigned n=0;n<32&&wire.size<wire.bytes.size();++n){
        pollfd p{fd,POLLIN,0};
        if(::poll(&p,1,100)<=0)break;
        const auto got=::recv(fd,wire.bytes.data()+wire.size,wire.bytes.size()-wire.size,MSG_DONTWAIT);
        if(got==0){wire.eof=true;break;}
        if(got<0)break;
        wire.size+=static_cast<std::size_t>(got);
    }
    return wire;
}
bool no_bytes(int fd) noexcept {
    char byte{};
    const auto got=::recv(fd,&byte,1,MSG_DONTWAIT);
    return got<0&&(errno==EAGAIN||errno==EWOULDBLOCK);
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
unsigned linux_web_preview_checks() noexcept {
    static SelectedRuntimeRoot root;
    if(root.local_stop()!=LocalStopStatus::delivered_mock||
       !root.initialize_thermal_denial()||!root.thermal_denial_observed())return 0;
    const auto get=root.local_web_preview(true,WebMethod::get,true,"gzip");
    const auto head=root.local_web_preview(true,WebMethod::head,false,{});
    if(get.status()!=200||head.status()!=200||!get.send_body()||head.send_body()||
       !get.content_length()||get.content_length()!=head.content_length())return 0;
    const auto header=expected_header(get.content_length());
    constexpr WebTransferBudget budget{1000000,500000};
    unsigned passed{};
    for(bool body:{true,false}){
        Pair pair;if(!pair.valid())return passed;
        const int fd=pair.owner;
        const WebTransferScope scope{body?1U:2U,1};
        Approval approval{&root};
        std::optional<LinuxWebPreview> response;
        response.emplace(pair.owner,scope,budget,body?get:head,approval.port());
        const auto reads=approval.reads;
        // Wrong generation cannot cause I/O, admission reads or cleanup.
        response->cancel({scope.connection+10,scope.request});
        if(!response->ready()||pair.owner!=-1||response->step({scope.connection,2})!=WebStep::ignored||
           approval.reads!=reads||!no_bytes(pair.peer))return passed;
        for(unsigned n=0;n<16&&response->ready();++n)(void)response->step(scope);
        const auto& wire=read_wire(pair.peer);
        if(!terminal_clean(*response)||response->end()!=WebLifecycleEnd::complete||
           response->acknowledged()!=(body?get.content_length():0)||!closed_fd(fd)||
           !wire.eof||!wire.text().starts_with(header)||
           wire.size!=header.size()+(body?get.content_length():0))return passed;
        if(body){
            for(std::size_t off=0;off<get.content_length();){
                const auto bytes=get.chunk(off,512);
                if(bytes.empty()||std::memcmp(wire.bytes.data()+header.size()+off,bytes.data(),bytes.size()))return passed;
                off+=bytes.size();
            }
        }
        // Deliberately reoccupy the released descriptor; stale operations
        // must not touch it. No descriptor-derived generation lookup.
        int other[2]{-1,-1};
        if(::socketpair(AF_UNIX,SOCK_STREAM,0,other)!=0)return passed;
        int reused=-1;
        if(other[0]==fd||other[1]==fd)reused=fd;
        else reused=::fcntl(other[0],F_DUPFD,fd);
        response->cancel(scope);
        const bool ignored=response->step(scope)==WebStep::ignored;
        response.reset(); // destructor must also leave the new descriptor live
        const bool stale_ok=reused==fd&&ignored&&::fcntl(reused,F_GETFD)>=0;
        if(reused>=0&&reused!=other[0]&&reused!=other[1])(void)::close(reused);
        (void)::close(other[0]);(void)::close(other[1]);
        if(!stale_ok)return passed;
        ++passed;
    }
    {
        Pair pair;if(!pair.valid())return passed;
        Approval approval{&root,0,0,0,false};const int fd=pair.owner;
        LinuxWebPreview response(pair.owner,{3,1},budget,get,approval.port());
        const auto& wire=read_wire(pair.peer);
        if(pair.owner!=-1||!terminal_clean(response)||!closed_fd(fd)||!wire.eof||wire.size)return passed;
        ++passed;
    }
    {
        int other[2]{-1,-1};if(::socketpair(AF_UNIX,SOCK_STREAM,0,other)!=0)return passed;
        const int fd=other[0];Approval approval{&root};
        LinuxWebPreview response(other[0],{4,1},budget,get,approval.port());
        const auto& wire=read_wire(other[1]);(void)::close(other[1]);
        if(other[0]!=-1||!terminal_clean(response)||approval.reads||!closed_fd(fd)||!wire.eof||wire.size)return passed;
        ++passed;
    }
    {
        Pair pair;if(!pair.valid())return passed;
        Approval approval{&root};const WebTransferScope scope{5,1};
        LinuxWebPreview response(pair.owner,scope,{1000000,20000},get,approval.port());
        if(!response.ready())return passed;
        (void)::usleep(30000);
        const auto retired=response.step(scope);
        const auto& wire=read_wire(pair.peer);
        if(retired!=WebStep::terminal||!terminal_clean(response)||response.acknowledged()||
           !wire.eof||wire.size||response.end()==WebLifecycleEnd::complete)return passed;
        ++passed;
    }
    for(bool late:{true,false}){
        Pair pair;if(!pair.valid())return passed;
        // Admission read 1=constructor, 2=step, 3=pre-send, 4=post-send.
        Approval approval{&root,0,late?4U:0U,late?0U:4U};
        const WebTransferScope scope{late?6U:7U,1};
        LinuxWebPreview response(pair.owner,scope,{250000,250000},get,approval.port());
        if(!response.ready())return passed;
        const auto step=response.step(scope);
        const auto reads=approval.reads;
        const auto& wire=read_wire(pair.peer);
        if(step!=WebStep::terminal||!terminal_clean(response)||reads!=4||
           response.end()!=WebLifecycleEnd::faulted||response.acknowledged()||
           !wire.eof||wire.text()!=header||response.step(scope)!=WebStep::ignored||
           approval.reads!=reads)return passed;
        ++passed;
    }
    {
        Pair pair;if(!pair.valid())return passed;
        const int fd=pair.owner;Approval approval{&root};
        {
            LinuxWebPreview response(pair.owner,{8,1},budget,get,approval.port());
            if(!response.ready()||response.step({8,1})!=WebStep::progressed)return passed;
        }
        const auto& wire=read_wire(pair.peer);
        if(!wire.eof||wire.text()!=header||!closed_fd(fd))return passed;
        ++passed;
    }
    {
        Pair pair;if(!pair.valid())return passed;
        Approval approval{&root};const WebTransferScope scope{9,1};
        LinuxWebPreview response(pair.owner,scope,budget,get,approval.port());
        if(!response.ready()||response.step(scope)!=WebStep::progressed)return passed;
        root.close(); // actual selected-root retirement, not a forged admission
        const auto step=response.step(scope);const auto& wire=read_wire(pair.peer);
        if(step!=WebStep::terminal||root.owner_available()||!terminal_clean(response)||
           response.end()==WebLifecycleEnd::complete||response.acknowledged()||
           !wire.eof||wire.text()!=header)return passed;
        ++passed;
    }
    return passed;
}
}
