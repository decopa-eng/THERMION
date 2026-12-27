#include "thm/loopback_websocket.hpp"
#include "thm/native_printer_advisory.hpp"
#include "thm/network_status_owner.hpp"
#include <algorithm>
#include <openssl/evp.h>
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
    Fd listener,client,server;unsigned port{};
    Connection(){
        listener.value=socket(AF_INET,SOCK_STREAM,0);client.value=socket(AF_INET,SOCK_STREAM,0);
        sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);socklen_t len=sizeof(a);
        if(listener.value<0||client.value<0||bind(listener.value,reinterpret_cast<sockaddr*>(&a),len)||
           listen(listener.value,1)||getsockname(listener.value,reinterpret_cast<sockaddr*>(&a),&len)||
           connect(client.value,reinterpret_cast<sockaddr*>(&a),len))std::abort();
        port=ntohs(a.sin_port);server.value=accept(listener.value,nullptr,nullptr);if(server.value<0)std::abort();
        timeval timeout{1,0};
        if(setsockopt(server.value,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout))||
           setsockopt(server.value,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout)))std::abort();
    }
    bool read_exact(std::span<std::uint8_t> actual){
        std::size_t used{};
        while(used<actual.size()){
            auto rc=recv(server.value,actual.data()+used,actual.size()-used,0);
            if(rc<0&&errno==EINTR)continue;
            if(rc<=0)return false;
            used+=static_cast<std::size_t>(rc);
        }return true;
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

std::string accept_for(std::string_view key){
    auto input=std::string(key)+"258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    std::array<unsigned char,EVP_MAX_MD_SIZE> digest{};unsigned int n{};
    std::array<unsigned char,29> encoded{};
    if(EVP_Digest(input.data(),input.size(),digest.data(),&n,EVP_sha1(),nullptr)!=1||n!=20||
       EVP_EncodeBlock(encoded.data(),digest.data(),20)!=28)std::abort();
    return std::string(reinterpret_cast<char const*>(encoded.data()),28);
}
Bytes text_frame(std::string_view body){
    Bytes p{0x81};if(body.size()>=126){p.push_back(126);p.push_back(static_cast<std::uint8_t>(body.size()/256));p.push_back(static_cast<std::uint8_t>(body.size()%256));}
    else p.push_back(static_cast<std::uint8_t>(body.size()));
    p.insert(p.end(),body.begin(),body.end());return p;
}
enum class Scenario { good,empty_close,bad_accept,missing_upgrade,extension,duplicate,oversize_header,missing_response,invalid_frame,short_frame,bad_close };
std::optional<SessionPayload> exchange(SessionToken t,Bytes const& frame,Scenario s){
    Connection c;bool served=false;
    std::jthread worker([&]{
        std::string req;std::array<std::uint8_t,1> ch{};
        while(req.size()<256&&!req.ends_with("\r\n\r\n")){
            if(!c.read_exact(ch))return;
            req.push_back(static_cast<char>(ch[0]));
        }
        auto prefix="GET /thermion/advisory HTTP/1.1\r\nHost: 127.0.0.1:"+std::to_string(c.port)+
            "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: ";
        constexpr std::string_view suffix="\r\nSec-WebSocket-Version: 13\r\n\r\n";
        if(!req.starts_with(prefix)||!req.ends_with(suffix)||req.size()!=prefix.size()+24+suffix.size())return;
        auto key=std::string_view(req).substr(prefix.size(),24);
        if(!key.ends_with("=="))return;
        for(char x:key.substr(0,22))if(!((x>='A'&&x<='Z')||(x>='a'&&x<='z')||(x>='0'&&x<='9')||x=='+'||x=='/'))return;
        if(s==Scenario::missing_response){served=true;return;}
        std::string response="HTTP/1.1 101 Switching Protocols\r\n";
        if(s!=Scenario::missing_upgrade)response+="uPgRaDe: WebSocket\r\n";
        response+="Connection: upgrade\r\nSec-WebSocket-Accept: "+(s==Scenario::bad_accept?std::string(28,'x'):accept_for(key))+"\r\n";
        if(s==Scenario::extension)response+="Sec-WebSocket-Extensions: permessage-deflate\r\n";
        if(s==Scenario::duplicate)response+="Connection: Upgrade\r\n";
        if(s==Scenario::oversize_header)response+="X-Test: "+std::string(512,'a')+"\r\n";
        response+="\r\n";
        if(!c.send_bytes({reinterpret_cast<std::uint8_t const*>(response.data()),response.size()}))return;
        if(s==Scenario::bad_accept||s==Scenario::missing_upgrade||s==Scenario::extension||s==Scenario::duplicate||s==Scenario::oversize_header){served=true;return;}
        if(!c.send_bytes(frame))return;
        if(s==Scenario::short_frame){served=shutdown(c.server.value,SHUT_WR)==0;return;}
        if(s==Scenario::invalid_frame){served=true;return;}
        std::array<std::uint8_t,8> close{};
        if(!c.read_exact(close)||close[0]!=0x88||close[1]!=0x82||
           (close[6]^close[2])!=3||(close[7]^close[3])!=232)return;
        if(s==Scenario::empty_close){constexpr std::array<std::uint8_t,2> ack{0x88,0};served=c.send_bytes(ack);return;}
        std::array<std::uint8_t,4> ack{0x88,2,3,232};
        if(s==Scenario::bad_close)ack[3]=233;
        served=c.send_bytes(ack);
    });
    auto p=loopback_websocket_read(c.client.value,t,s==Scenario::missing_response?100ms:750ms);
    worker.join();check(served,"exact upgrade and close transcript");return p;
}
template<pa::PrinterProvider Provider>
void integration(std::string_view name){
    using A=pa::PrinterActivity;using I=AdvisoryIngest;using L=TransportLane;
    NetworkStatusOwner wifi(20);NetworkIdentity id{1,1};SessionToken t{L::websocket,id,1,1};
    pa::AdvisoryConfig config{{Provider,11,22},true,true,false,3,0,0};
    NativePrinterAdvisory<Provider,L::websocket> owner(wifi.port(),config);
    check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&owner.begin(id,1,10,0),"session begin");
    auto body="{\"provider\":\""+std::string(name)+"\",\"model\":11,\"firmware\":22,\"link\":1,\"session\":1,\"sequence\":1,\"activity\":{\"at\":0,\"value\":\"printing\"},\"progress_permille\":{\"at\":0,\"value\":420}}";
    auto p=exchange(t,text_frame(body),Scenario::good);
    check(p&&owner.start(t,p->size,2,0)==R::accepted&&owner.fragment(t,0,std::span(p->bytes).first(p->size),true,0)==R::complete&&owner.ingest(t,0)==I::accepted&&owner.notify(t,true,0)==R::notified,"linked advisory owner");
    auto v=owner.view(0);check(v.observation.activity&&v.observation.activity->value==A::printing&&v.observation.progress_permille&&v.observation.progress_permille->value==420,"typed observation");
    check(p&&owner.start(t,p->size,2,0)==R::refused,"replay");
    check(!owner.view(4).observation.activity,"receipt expiry");
}
void exercise(){
    check(accept_for("dGhlIHNhbXBsZSBub25jZQ==")=="s3pPLMBiTxaQ9kYGzzhZRbK+xOo=","RFC accept vector");
    integration<pa::PrinterProvider::klipper>("klipper");integration<pa::PrinterProvider::snapmaker>("snapmaker");
    SessionToken t{TransportLane::websocket,{1,1},1,1};auto f=text_frame("{}");
    for(auto s:{Scenario::bad_accept,Scenario::missing_upgrade,Scenario::extension,Scenario::duplicate,Scenario::oversize_header,Scenario::missing_response})
        check(!exchange(t,f,s),"invalid upgrade");
    check(exchange(t,f,Scenario::empty_close).has_value(),"empty close acknowledgement");
    check(!exchange(t,f,Scenario::bad_close),"unexpected close code");
    auto bad=f;bad[0]=0x01;check(!exchange(t,bad,Scenario::invalid_frame),"fragment refused");
    bad=f;bad[1]|=0x80;check(!exchange(t,bad,Scenario::invalid_frame),"masked server refused");
    bad=f;bad[0]=0x82;check(!exchange(t,bad,Scenario::invalid_frame),"binary refused");
    check(!exchange(t,Bytes{0x81,2,0xc0,0xaf},Scenario::invalid_frame),"invalid UTF8");
    check(!exchange(t,Bytes{0x81,126,0,2,'{','}'},Scenario::invalid_frame),"noncanonical length");
    check(!exchange(t,Bytes{0x81,126,1,0},Scenario::invalid_frame),"oversized length");
    bad=f;bad.pop_back();check(!exchange(t,bad,Scenario::short_frame),"truncated frame");
    check(exchange(t,text_frame(std::string(252,'x')),Scenario::good).has_value(),"exact frame capacity");
    check(!loopback_websocket_read(-1,t,500ms),"bad descriptor");
    Connection c;auto wrong=t;wrong.operation=0;
    check(!loopback_websocket_read(c.client.value,wrong,500ms),"invalid operation");
    wrong=t;wrong.lane=TransportLane::http;check(!loopback_websocket_read(c.client.value,wrong,500ms),"wrong lane");
    check(!loopback_websocket_read(c.client.value,t,0ms)&&!loopback_websocket_read(c.client.value,t,1001ms),"invalid budget");
    char ch{};auto rc=recv(c.server.value,&ch,1,MSG_DONTWAIT);
    check(rc<0&&(errno==EAGAIN||errno==EWOULDBLOCK),"invalid input sends nothing");
}
}
int main(){exercise();std::printf("THERMION_SOFTWARE_LOOPBACK_WEBSOCKET %u/%u\n",n-failed,n);return failed?1:0;}
