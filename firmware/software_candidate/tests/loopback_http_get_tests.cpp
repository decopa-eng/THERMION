#include "thm/loopback_http_get.hpp"
#include "thm/prusalink_observation.hpp"
#include "thm/moonraker_observation.hpp"
#include "thm/network_status_owner.hpp"
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
using namespace thm::candidate;
namespace {
using namespace std::chrono_literals;
using Q=ReadOnlyQuery;using R=SessionResult;
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
struct Fd{int value{-1};~Fd(){if(value>=0)close(value);}Fd()=default;Fd(Fd const&)=delete;Fd& operator=(Fd const&)=delete;};
struct Connection{
    Fd listener,client,server;unsigned port{};
    Connection(){
        listener.value=socket(AF_INET,SOCK_STREAM,0);client.value=socket(AF_INET,SOCK_STREAM,0);
        sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);socklen_t len=sizeof(a);
        if(listener.value<0||client.value<0||bind(listener.value,reinterpret_cast<sockaddr*>(&a),len)||
           listen(listener.value,1)||getsockname(listener.value,reinterpret_cast<sockaddr*>(&a),&len)||
           connect(client.value,reinterpret_cast<sockaddr*>(&a),len))std::abort();
        port=ntohs(a.sin_port);server.value=accept(listener.value,nullptr,nullptr);
        if(server.value<0)std::abort();
        timeval timeout{1,0};
        if(setsockopt(server.value,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout))||
           setsockopt(server.value,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout)))std::abort();
    }
    std::string request(std::string_view path)const{
        return "GET "+std::string(path)+" HTTP/1.1\r\nHost: 127.0.0.1:"+std::to_string(port)+
            "\r\nAccept: application/json\r\nConnection: close\r\n\r\n";
    }
    bool respond(std::string_view expected,std::string_view response,bool eof=true){
        std::array<char,256> buf{};std::size_t used{};
        while(used<buf.size()){
            auto rc=recv(server.value,buf.data()+used,buf.size()-used,0);
            if(rc<0&&errno==EINTR)continue;
            if(rc<=0)return false;
            used+=static_cast<std::size_t>(rc);
            if(std::string_view(buf.data(),used).ends_with("\r\n\r\n"))break;
        }
        if(std::string_view(buf.data(),used)!=expected)return false;
        // Deliberately issue one byte per send; TCP may coalesce them.
        for(char c:response){
            ssize_t rc;
            do{rc=send(server.value,&c,1,MSG_NOSIGNAL);}while(rc<0&&errno==EINTR);
            if(rc!=1)return false;
        }
        return !eof||shutdown(server.value,SHUT_WR)==0;
    }
};
std::string frame(std::string_view body){
    return "HTTP/1.1 200 OK\r\nContent-Length: "+std::to_string(body.size())+
        "\r\nContent-Type: application/json\r\nConnection: close\r\n\r\n"+std::string(body);
}
std::optional<SessionPayload> exchange(Q q,SessionToken t,std::string_view response,bool eof=true,
    std::chrono::milliseconds budget=500ms){
    Connection c;bool served=false;auto expected=c.request(q==Q::prusalink_status?prusalink_query:moonraker_query);
    std::jthread worker([&]{served=c.respond(expected,response,eof);});
    auto p=loopback_http_get(c.client.value,q,t,budget);
    worker.join();check(served,"exact outbound GET and peer response");
    return p;
}
template<class Owner>
bool deliver(Owner& owner,SessionPayload const& p){
    return owner.start(p.token,p.size,3,0)==R::accepted&&
        owner.fragment(p.token,0,std::span(p.bytes).first(p.size),true,0)==R::complete&&
        owner.ingest(p.token,0)&&owner.notify(p.token,true,0)==R::notified;
}
void exercise(){
    NetworkIdentity id{1,1};SessionToken t{TransportLane::http,id,1,1};NetworkStatusOwner wifi(20);
    check(wifi.submit({id,1,0,LinkPhase::addressed},0),"network");
    pa::AdvisoryConfig pc{{pa::PrinterProvider::prusa,11,22},true,true,false,3,0,0};
    PrusaLinkOwner prusa(wifi.port(),pc);check(prusa.begin(id,1,10,0),"Prusa owner");
    auto f=frame(R"({"printer":{"state":"PRINTING"},"job":{"progress":25}})");
    auto p=exchange(Q::prusalink_status,t,f);
    check(p&&p->token==t&&p->size==f.size(),"complete bounded response");
    check(p&&deliver(prusa,*p),"Prusa actual linked owner");
    check(prusa.view(0).observation.progress_permille&&prusa.view(0).observation.progress_permille->value==250,"Prusa advisory");
    check(p&&!deliver(prusa,*p),"replay denied by owner");
    pa::AdvisoryConfig kc{{pa::PrinterProvider::klipper,11,22},true,true,false,3,0,0};
    MoonrakerOwner klipper(wifi.port(),kc);check(klipper.begin(id,1,10,0),"Moonraker owner");
    auto k=frame(R"({"result":{"eventtime":1,"status":{"webhooks":{"state":"ready"},"print_stats":{"state":"printing"},"virtual_sdcard":{"progress":0.5}}}})");
    p=exchange(Q::moonraker_status,t,k);check(p&&deliver(klipper,*p),"Moonraker actual linked owner");
    check(klipper.view(0).observation.progress_permille&&klipper.view(0).observation.progress_permille->value==500,"Moonraker advisory");
    check(!exchange(Q::prusalink_status,t,f.substr(0,f.size()-1)),"truncated body");
    check(!exchange(Q::prusalink_status,t,f+"x"),"trailing byte");
    check(!exchange(Q::prusalink_status,t,f+f),"oversized or pipelined response");
    check(!exchange(Q::prusalink_status,t,""),"empty response");
    check(!exchange(Q::prusalink_status,t,"HTTP/1.1 302 Found\r\n\r\n"),"redirect refused");
    check(!exchange(Q::prusalink_status,t,f,false,100ms),"missing EOF bounded");
    auto exact=frame(std::string(1,'x'));
    std::size_t body_size=1;
    while(exact.size()<session_capacity){++body_size;exact=frame(std::string(body_size,'x'));}
    check(exact.size()==session_capacity&&exchange(Q::prusalink_status,t,exact).has_value(),"exact capacity");
    check(!exchange(Q::prusalink_status,t,frame(std::string(body_size+1,'x'))),"capacity plus one");
    check(!loopback_http_get(-1,Q::prusalink_status,t,500ms),"bad descriptor");
    int pair[2]{};if(socketpair(AF_UNIX,SOCK_STREAM,0,pair))std::abort();
    check(!loopback_http_get(pair[0],Q::prusalink_status,t,500ms),"non TCP refused");close(pair[0]);close(pair[1]);
    Connection c;
    check(!loopback_http_get(c.client.value,Q::prusalink_status,t,0ms)&&
          !loopback_http_get(c.client.value,Q::prusalink_status,t,1001ms),"budget bounds");
    check(!loopback_http_get(c.client.value,static_cast<Q>(255),t,500ms),"unknown query");
    auto bad=t;bad.operation=0;check(!loopback_http_get(c.client.value,Q::prusalink_status,bad,500ms),"zero operation");
    bad=t;bad.lane=TransportLane::mqtt;check(!loopback_http_get(c.client.value,Q::prusalink_status,bad,500ms),"wrong lane");
    char ch{};auto rc=recv(c.server.value,&ch,1,MSG_DONTWAIT);
    check(rc<0&&(errno==EAGAIN||errno==EWOULDBLOCK),"invalid input sends nothing");
    check(!prusa.view(4).observation.activity,"prior data expires independently");
}
}
int main(){exercise();std::printf("THERMION_SOFTWARE_LOOPBACK_HTTP_GET %u/%u\n",n-failed,n);return failed?1:0;}
