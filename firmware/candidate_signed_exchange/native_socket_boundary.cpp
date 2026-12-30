#include "fixture_abort.hpp"
#include "native_socket_boundary.hpp"
#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <poll.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <thread>
namespace thm::qualification::native_test {
namespace {
thread_local SocketBoundaryProbe* active{};
void complete(SocketBoundaryProbe& p,int fd,std::ptrdiff_t result,int error) noexcept {
    ++p.calls;
    if(p.calls!=1)return;
    p.fd=fd;p.result=result;p.error=error;
    p.before=platform_monotonic_tick();
    // Preserve the actual OS result. Delay only its return to the serialized
    // owner, modeling scheduling/SDK boundary latency with the real clock.
    if(p.late&&p.before&&*p.before<p.deadline)
        std::this_thread::sleep_for(std::chrono::microseconds(p.deadline-*p.before+10000));
    p.after=platform_monotonic_tick();
}
}
SocketBoundaryScope::SocketBoundaryScope(SocketBoundaryProbe& probe) noexcept {
    if(active)::thm::qualification::test_diagnostic::abort_at();
    active=&probe;
}
SocketBoundaryScope::~SocketBoundaryScope(){active=nullptr;}
}
extern "C" ssize_t __real_recv(int,void*,std::size_t,int);
extern "C" int __real_poll(pollfd*,nfds_t,int);
extern "C" ssize_t __wrap_recv(int fd,void* buffer,std::size_t size,int flags){
    using namespace thm::qualification::native_test;
    const auto result=__real_recv(fd,buffer,size,flags);
    const int error=errno;
    if(active&&active->boundary==SocketBoundary::receive&&active->fd==fd&&flags==MSG_DONTWAIT)
        complete(*active,fd,result,error);
    errno=error;
    return result;
}
extern "C" int __wrap_poll(pollfd* fds,nfds_t count,int timeout){
    using namespace thm::qualification::native_test;
    const auto result=__real_poll(fds,count,timeout);
    const int error=errno;
    // One synchronous owner turn on this thread; no global delay or
    // fabricated readiness. The connection is deliberately queue-blocked.
    if(active&&active->boundary==SocketBoundary::connect_poll&&count==1&&fds&&timeout==0&&fds[0].events==POLLOUT)
        complete(*active,fds[0].fd,result,error);
    errno=error;
    return result;
}
extern "C" ssize_t __real_send(int,void const*,std::size_t,int);
extern "C" int __real_shutdown(int,int);
extern "C" ssize_t __wrap_send(int fd,void const* buffer,std::size_t size,int flags){
    using namespace thm::qualification::native_test;
    const auto result=__real_send(fd,buffer,size,flags);
    const int error=errno;
    if(active&&(active->fd==fd||active->boundary==SocketBoundary::worker_transmit)&&(flags&MSG_DONTWAIT)){
        ++active->send_calls;
        if(active->boundary==SocketBoundary::transmit||active->boundary==SocketBoundary::worker_transmit)complete(*active,fd,result,error);
    }
    errno=error;
    return result;
}
extern "C" int __wrap_shutdown(int fd,int how){
    using namespace thm::qualification::native_test;
    const auto result=__real_shutdown(fd,how);
    const int error=errno;
    if(active&&active->fd==fd&&how==SHUT_WR){
        ++active->shutdown_calls;
        if(active->boundary==SocketBoundary::write_shutdown)complete(*active,fd,result,error);
    }
    errno=error;
    return result;
}

extern "C" int __real_close(int);
extern "C" int __wrap_close(int fd){
    using namespace thm::qualification::native_test;
    const auto result=__real_close(fd);
    const int error=errno;
    if(active&&active->fd==fd&&active->boundary==SocketBoundary::descriptor_close)
        complete(*active,fd,result,error);
    errno=error;
    return result;
}

extern "C" int __real_accept(int,sockaddr*,socklen_t*);
extern "C" int __wrap_accept(int fd,sockaddr* address,socklen_t* length){
    using namespace thm::qualification::native_test;
    const auto result=__real_accept(fd,address,length);
    const int error=errno;
    // A single serialized listener call passes null address outputs.
    if(active&&active->boundary==SocketBoundary::accept_result&&
       (active->fd<0||active->fd==fd)&&!address&&!length)
        complete(*active,fd,result,error);
    errno=error;
    return result;
}

extern "C" int __real_socket(int,int,int);
extern "C" int __wrap_socket(int domain,int type,int protocol){
    using namespace thm::qualification::native_test;
    const auto result=__real_socket(domain,type,protocol);
    const int error=errno;
    if(active&&active->boundary==SocketBoundary::socket_create&&
       domain==AF_INET&&type==SOCK_STREAM&&protocol==IPPROTO_TCP)
        complete(*active,result,result,error);
    errno=error;
    return result;
}
