#include "web_tcp_worker.hpp"
#include <cerrno>
#include <fcntl.h>
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
#include "lwip/sockets.h"
#include "lwip/inet.h"
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
namespace thm::qualification {
namespace {
bool local_address(sockaddr_in const& a,socklen_t n) noexcept {
    return n==sizeof(a)&&a.sin_family==AF_INET&&
        ntohl(a.sin_addr.s_addr)==INADDR_LOOPBACK&&a.sin_port!=0;
}
}
WebTcpWorker::~WebTcpWorker() noexcept {retire();}
bool WebTcpWorker::live(WebWorkerCommand const& q) noexcept {
    auto const now=platform_monotonic_tick();
    if(channel_.stop_state()!=WebWorkerStop::running||!now||
       (last_&&*now<*last_)||*now<q.submitted||*now>=q.cutoff)return false;
    last_=now;
    return true;
}
bool WebTcpWorker::close_one(int& owned) noexcept {
    const int fd=owned;
    owned=-1; // never retry an ambiguous numeric handle
    if(fd<0)return true;
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
    const bool released=lwip_close(fd)==0;
#else
    const bool released=close(fd)==0;
#endif
    if(!released)release_known_=false;
    return released;
}
void WebTcpWorker::retire() noexcept {
    retired_=true;scope_=0;port_=0;
    (void)close_one(listener_);(void)close_one(peer_);
}
void WebTcpWorker::execute(WebWorkerCommand const& q,WebWorkerResult& r) noexcept {
    // Reset every field, including the full payload, before processing a
    // new command. No stale bytes or freshness from a prior completion.
    r.ticket=q.ticket;r.scope=q.scope;r.outcome=WebWorkerOutcome::refused;
    r.port=0;r.size=0;r.bytes.fill(0);r.worker_current=true;
    if(retired_||!live(q)){r.worker_current=false;retire();return;}
    // Each SDK call may stall; never call another ordinary operation after
    // a witnessed stop/deadline. Cleanup itself belongs only to this worker.
    const auto check=[&]() noexcept {
        if(live(q))return true;
        r.worker_current=false;retire();return false;
    };
    const auto fault=[&]() noexcept {
        r.outcome=WebWorkerOutcome::uncertain;retire();
    };
    const auto nonblocking=[&](int fd) noexcept {
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
        return lwip_fcntl(fd,F_SETFL,O_NONBLOCK)>=0;
#else
        const int flags=fcntl(fd,F_GETFL,0);
        return flags>=0&&check()&&fcntl(fd,F_SETFL,flags|O_NONBLOCK)>=0;
#endif
    };
    switch(q.op){
        case WebWorkerOp::open:{
            if(opened_)break;
            opened_=true;
            listener_=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
            if(listener_<0){fault();break;}
            if(!check())break;
            if(!nonblocking(listener_)){fault();break;}
            if(!check())break;
            sockaddr_in address{};address.sin_family=AF_INET;
            address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
            socklen_t n=sizeof(address);
            if(bind(listener_,reinterpret_cast<sockaddr*>(&address),n)!=0){fault();break;}
            if(!check())break;
            if(listen(listener_,1)!=0){fault();break;}
            if(!check())break;
            if(getsockname(listener_,reinterpret_cast<sockaddr*>(&address),&n)!=0||
               !local_address(address,n)){fault();break;}
            if(!check())break;
            port_=ntohs(address.sin_port);r.port=port_;r.outcome=WebWorkerOutcome::accepted;
            break;
        }
        case WebWorkerOp::accept:{
            if(listener_<0||peer_>=0)break;
            if(high_water_==std::numeric_limits<std::uint64_t>::max()){fault();break;}
            sockaddr_in remote{};socklen_t n=sizeof(remote);
            peer_=accept(listener_,reinterpret_cast<sockaddr*>(&remote),&n);
            const int error=errno;
            if(peer_<0){
                if(error==EAGAIN||error==EWOULDBLOCK)r.outcome=WebWorkerOutcome::would_block;
                else fault();
                break;
            }
            ++high_water_; // actual accept irreversibly consumes this scope
            if(!check())break;
            if(!local_address(remote,n)||!nonblocking(peer_)){fault();break;}
            if(!check())break;
            sockaddr_in own{};n=sizeof(own);
            if(getsockname(peer_,reinterpret_cast<sockaddr*>(&own),&n)!=0||
               !local_address(own,n)||ntohs(own.sin_port)!=port_){fault();break;}
            if(!check())break;
            // Only a child of this private TCP listener can mint a scope.
            scope_=high_water_;r.scope=scope_;r.outcome=WebWorkerOutcome::accepted;
            break;
        }
        case WebWorkerOp::read:case WebWorkerOp::write:{
            if(peer_<0||q.scope!=scope_)break;
            const auto count=q.op==WebWorkerOp::read?
                recv(peer_,r.bytes.data(),q.size,MSG_DONTWAIT):
#if defined(ESP_PLATFORM) && !defined(CONFIG_IDF_TARGET_LINUX)
                send(peer_,q.bytes.data(),q.size,MSG_DONTWAIT);
#else
                send(peer_,q.bytes.data(),q.size,MSG_DONTWAIT|MSG_NOSIGNAL);
#endif
            const int error=errno;
            if(count>0&&static_cast<std::size_t>(count)<=q.size){
                r.size=static_cast<std::size_t>(count);r.outcome=WebWorkerOutcome::accepted;
            }else if(count==0&&q.op==WebWorkerOp::read)r.outcome=WebWorkerOutcome::eof;
            else if(count<0&&(error==EAGAIN||error==EWOULDBLOCK))
                r.outcome=WebWorkerOutcome::would_block;
            else fault();
            break;
        }
        case WebWorkerOp::release:
            if(peer_<0||q.scope!=scope_)break;
            scope_=0;
            if(close_one(peer_))r.outcome=WebWorkerOutcome::released;
            else fault();
            break;
        default:fault();break;
    }
    // Preserve accepted bytes/release truth even when the final boundary
    // consumed the original deadline; owner sees diagnostic only.
    (void)check();
}
bool WebTcpWorker::turn() noexcept {
    if(channel_.claim_slot()){
        // Exclusive working state: the owner cannot touch either buffer
        // until done and exact take. Do not access these after publication.
        execute(channel_.command_,channel_.result_);
        // A rejected working publication has already quarantined its exact
        // command. Retire sockets, never report a released channel or retry.
        if(!channel_.complete(channel_.result_)){retire();return true;}
        // Clock failure, uncertain I/O or a witnessed STOP already
        // retired the resource domain inside execute(). Publish terminal
        // cleanup without requiring an owner to consume the stale result.
        // The retained result cannot be current: expiry/STOP cleared its
        // worker_current bit, or the operation outcome is uncertain.
        if(retired_)return channel_.retire_worker(release_known_);
    }
    // Classify one acquired STOP observation. If STOP arrives after a
    // running sample, return nonterminal and let the next turn retire.
    // A second read here could see requested and exit without any release
    // acknowledgement, leaving the owner permanently in requested.
    const auto stop=channel_.stop_state();
    if(stop==WebWorkerStop::requested){
        retire();
        return channel_.acknowledge_stop(release_known_);
    }
    return stop!=WebWorkerStop::running;
}
}
