#include "thm/loopback_mqtt.hpp"
#include "thm/bambu_report_observation.hpp"
#include "thm/network_status_owner.hpp"
#include <algorithm>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>
using namespace thm::candidate;
namespace {
using namespace std::chrono_literals;
using R=SessionResult;
using Bytes=std::vector<std::uint8_t>;
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
struct Fd{int value{-1};~Fd(){if(value>=0)close(value);}Fd()=default;Fd(Fd const&)=delete;Fd& operator=(Fd const&)=delete;};
struct Connection{
    Fd listener,client,server;
    Connection(){
        listener.value=socket(AF_INET,SOCK_STREAM,0);client.value=socket(AF_INET,SOCK_STREAM,0);
        sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);socklen_t len=sizeof(a);
        if(listener.value<0||client.value<0||bind(listener.value,reinterpret_cast<sockaddr*>(&a),len)||
           listen(listener.value,1)||getsockname(listener.value,reinterpret_cast<sockaddr*>(&a),&len)||
           connect(client.value,reinterpret_cast<sockaddr*>(&a),len))std::abort();
        server.value=accept(listener.value,nullptr,nullptr);if(server.value<0)std::abort();
        timeval timeout{1,0};
        if(setsockopt(server.value,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout))||
           setsockopt(server.value,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout)))std::abort();
    }
    bool expect(std::span<std::uint8_t const> expected){
        std::array<std::uint8_t,256> actual{};std::size_t used{};
        if(expected.size()>actual.size())return false;
        while(used<expected.size()){
            auto rc=recv(server.value,actual.data()+used,expected.size()-used,0);
            if(rc<0&&errno==EINTR)continue;
            if(rc<=0)return false;
            used+=static_cast<std::size_t>(rc);
        }
        return std::equal(expected.begin(),expected.end(),actual.begin());
    }
    bool send_bytes(std::span<std::uint8_t const> bytes){
        for(auto c:bytes){ssize_t rc;do{rc=send(server.value,&c,1,MSG_NOSIGNAL);}while(rc<0&&errno==EINTR);if(rc!=1)return false;}
        return true;
    }
};
Bytes publish(std::string_view topic,std::string_view body){
    Bytes p{0x30};auto size=2+topic.size()+body.size();
    if(size>=128){p.push_back(static_cast<std::uint8_t>((size%128)|0x80));p.push_back(static_cast<std::uint8_t>(size/128));}
    else p.push_back(static_cast<std::uint8_t>(size));
    p.push_back(0);p.push_back(static_cast<std::uint8_t>(topic.size()));
    p.insert(p.end(),topic.begin(),topic.end());p.insert(p.end(),body.begin(),body.end());return p;
}
enum class Scenario { good,bad_connect,bad_subscribe,wrong_id,missing_ack,short_frame,invalid_frame };
std::optional<SessionPayload> exchange(SessionToken t,std::string_view serial,Bytes const& frame,Scenario s){
    Connection c;bool served=false;
    auto topic="device/"+std::string(serial)+"/report";
    std::jthread worker([&]{
        constexpr std::array<std::uint8_t,22> connect{0x10,20,0,4,'M','Q','T','T',4,2,0,0,0,8,'t','h','m','-','t','e','s','t'};
        if(!c.expect(connect))return;
        auto ack=std::array<std::uint8_t,4>{0x20,2,0,0};if(s==Scenario::bad_connect)ack[3]=5;
        if(!c.send_bytes(ack))return;
        if(s==Scenario::bad_connect){served=true;return;}
        Bytes sub{0x82,static_cast<std::uint8_t>(topic.size()+5),0,1,0,static_cast<std::uint8_t>(topic.size())};
        sub.insert(sub.end(),topic.begin(),topic.end());sub.push_back(0);
        if(!c.expect(sub))return;
        if(s==Scenario::missing_ack){served=true;return;}
        auto suback=std::array<std::uint8_t,5>{0x90,3,0,1,0};
        if(s==Scenario::bad_subscribe)suback[4]=0x80;
        if(s==Scenario::wrong_id)suback[3]=2;
        if(!c.send_bytes(suback))return;
        if(s==Scenario::bad_subscribe||s==Scenario::wrong_id){served=true;return;}
        if(!c.send_bytes(frame))return;
        if(s==Scenario::short_frame){served=shutdown(c.server.value,SHUT_WR)==0;return;}
        if(s==Scenario::invalid_frame){served=true;return;}
        constexpr std::array<std::uint8_t,2> disconnect{0xe0,0};
        served=c.expect(disconnect);
    });
    auto p=loopback_bambu_report(c.client.value,serial,t,s==Scenario::missing_ack?100ms:750ms);
    worker.join();check(served,"exact broker transcript");return p;
}
void exercise(){
    NetworkStatusOwner wifi(20);NetworkIdentity id{1,1};SessionToken t{TransportLane::mqtt,id,1,1};
    pa::AdvisoryConfig config{{pa::PrinterProvider::bambu,11,22},true,true,false,3,0,0};
    BambuReportOwner owner(wifi.port(),config,"ABC123");
    check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&owner.begin(id,1,10,0),"owner begin");
    auto f=publish("device/ABC123/report",R"({"print":{"command":"push_status","gcode_state":"RUNNING","mc_percent":42}})");
    auto p=exchange(t,"ABC123",f,Scenario::good);
    check(p&&p->token==t&&p->size==f.size(),"bounded report");
    check(p&&owner.start(t,p->size,2,0)==R::accepted&&owner.fragment(t,0,std::span(p->bytes).first(p->size),true,0)==R::complete&&owner.ingest(t,0)&&owner.notify(t,true,0)==R::notified,"actual Bambu owner");
    check(owner.view(0).observation.progress_permille&&owner.view(0).observation.progress_permille->value==420,"typed status");
    check(p&&owner.start(t,p->size,2,0)==R::refused,"replay");
    ++t.operation;
    for(auto s:{Scenario::bad_connect,Scenario::bad_subscribe,Scenario::wrong_id,Scenario::missing_ack})
        check(!exchange(t,"ABC123",f,s),"bad handshake");
    auto short_f=f;short_f.pop_back();check(!exchange(t,"ABC123",short_f,Scenario::short_frame),"truncation");
    check(!exchange(t,"ABC123",publish("device/OTHER/report","{}"),Scenario::invalid_frame),"wrong topic");
    auto retained=f;retained[0]=0x31;check(!exchange(t,"ABC123",retained,Scenario::invalid_frame),"retained refused");
    check(!exchange(t,"ABC123",Bytes{0x30,0x80,0},Scenario::invalid_frame),"noncanonical length");
    check(!exchange(t,"ABC123",Bytes{0x30,0xfe,0x7f},Scenario::invalid_frame),"oversize header");
    auto serial=std::string(32,'A');
    check(exchange(t,serial,publish("device/"+serial+"/report",std::string(205,'x')),Scenario::good).has_value(),"maximum topic and capacity");
    check(!loopback_bambu_report(-1,"ABC",t,500ms),"invalid descriptor");
    Connection c;
    for(auto bad:{"","a","A/B","+","#","A B"})check(!loopback_bambu_report(c.client.value,bad,t,500ms),"bad serial");
    check(!loopback_bambu_report(c.client.value,std::string(33,'A'),t,500ms),"serial length");
    check(!loopback_bambu_report(c.client.value,"ABC",t,0ms)&&!loopback_bambu_report(c.client.value,"ABC",t,1001ms),"budget");
    auto bad=t;bad.lane=TransportLane::http;check(!loopback_bambu_report(c.client.value,"ABC",bad,500ms),"lane");
    bad=t;bad.operation=0;check(!loopback_bambu_report(c.client.value,"ABC",bad,500ms),"operation");
    char ch{};auto rc=recv(c.server.value,&ch,1,MSG_DONTWAIT);check(rc<0&&(errno==EAGAIN||errno==EWOULDBLOCK),"invalid input sends nothing");
    check(!owner.view(4).observation.activity,"receipt age");
}
}
int main(){exercise();std::printf("THERMION_SOFTWARE_LOOPBACK_MQTT %u/%u\n",n-failed,n);return failed?1:0;}
