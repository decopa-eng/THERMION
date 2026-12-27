#include "thm/http_response_reader.hpp"
#include "thm/network_session_owner.hpp"
#include "thm/network_status_owner.hpp"
#include <cstdio>
#include <string_view>
#include <string>
using namespace thm::candidate;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr SessionToken token{TransportLane::http,{1,1},1,1};
constexpr std::string_view good="HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Type: application/json\r\n\r\n{}";
SessionPayload payload(std::string_view s){
    SessionPayload p{token,s.size(),{}};
    if(s.size()<=p.bytes.size())for(std::size_t i=0;i<s.size();++i)p.bytes[i]=static_cast<std::uint8_t>(s[i]);
    return p;
}
void parsing(){
    auto p=payload(good);auto r=parse_http_response(p);
    check(r&&r->token==token&&r->size==2&&r->body[0]=='{'&&r->body[1]=='}'&&r->body[2]==0,"valid response");
    check(parse_http_response(payload("HTTP/1.1 200 OK\r\ncontent-type:\tAPPLICATION/JSON \r\nCONTENT-LENGTH: 2\r\nConnection: close\r\n\r\n{}")).has_value(),"case and optional close");
    constexpr std::string_view bad[]={
        "HTTP/1.0 200 OK\r\nContent-Length: 2\r\nContent-Type: application/json\r\n\r\n{}",
        "HTTP/1.1 302 Found\r\nContent-Length: 2\r\nContent-Type: application/json\r\n\r\n{}",
        "HTTP/1.1 200 OK\nContent-Length: 2\nContent-Type: application/json\n\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 2\r\ncontent-length: 2\r\nContent-Type: application/json\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Type: application/json\r\nContent-Type: application/json\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Type: application/json\r\nTransfer-Encoding: chunked\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Type: application/json\r\nContent-Encoding: gzip\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Type: text/html\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Type: application/json; charset=utf-8\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length : 2\r\nContent-Type: application/json\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\n Content-Length: 2\r\nContent-Type: application/json\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: +2\r\nContent-Type: application/json\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 02\r\nContent-Type: application/json\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 0\r\nContent-Type: application/json\r\n\r\n",
        "HTTP/1.1 200 OK\r\nContent-Length: 99999999999999999999999999\r\nContent-Type: application/json\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 2, 2\r\nContent-Type: application/json\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 3\r\nContent-Type: application/json\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 1\r\nContent-Type: application/json\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Type: application/json\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Type: application/json\r\nConnection: keep-alive\r\n\r\n{}",
        "HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Type: application/json\r\nConnection: close\r\nConnection: close\r\n\r\n{}"
    };
    for(auto s:bad)check(!parse_http_response(payload(s)),"unsupported or malformed response");
    for(std::size_t i=0;i<good.size();++i)check(!parse_http_response(payload(good.substr(0,i))),"truncation at every byte");
    p=payload(good);p.size=p.bytes.size()+1;check(!parse_http_response(p),"oversized metadata");
    p=payload(good);p.token.lane=TransportLane::mqtt;check(!parse_http_response(p),"wrong lane");
    p=payload(good);p.token.network.address=0;check(!parse_http_response(p),"missing identity");
    std::string boundary="HTTP/1.1 200 OK\r\nContent-Length: 191\r\nContent-Type: application/json\r\n\r\n";
    // Header length is fixed for the three-digit length; fill the exact capacity.
    auto body_size=session_capacity-boundary.size();
    boundary.replace(boundary.find("191"),3,std::to_string(body_size));
    boundary.append(body_size,'x');
    auto max_response=parse_http_response(payload(boundary));
    check(boundary.size()==session_capacity&&max_response&&max_response->size==body_size,"exact capacity");
    boundary.push_back('x');check(!parse_http_response(payload(boundary)),"capacity plus one");
    check(!parse_http_response(payload("HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Type: application/json\r\nTransfer-Encoding: identity\r\n\r\n{}")),"all transfer encoding refused");
    // Framing succeeds even when JSON syntax fails: semantic validation is a separate contract.
    check(parse_http_response(payload("HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Type: application/json\r\n\r\n!!")).has_value(),"opaque body not semantic proof");
}
void integration(){
    using R=SessionResult;NetworkStatusOwner wifi(10);HttpSessionOwner owner(wifi.port());
    HttpResponseReader reader(SessionConsumer::api,owner.port());auto t=token;
    check(wifi.submit({t.network,1,0,LinkPhase::addressed},0)&&owner.begin(t.network,1,10,0)==R::accepted,"live HTTP session");
    auto send=[&](std::string_view s){auto p=payload(s);return owner.start(t,p.size,5,0)==R::accepted&&owner.fragment(t,0,std::span(p.bytes).first(p.size),true,0)==R::complete;};
    check(send(good),"complete envelope");check(reader.read(t,0).has_value()&&!reader.read(t,0),"one consumption");
    check(owner.notify(t,true,0)==R::notified,"notification independent");
    ++t.operation;check(send(good.substr(0,good.size()-1)),"structurally complete invalid response");
    check(!reader.read(t,0)&&!reader.read(t,0),"invalid response consumed not retried");
    check(owner.notify(t,false,0)==R::notification_failed,"explicit failure notification");
    ++t.operation;check(send(good),"complete before address change");
    check(wifi.submit({{1,2},2,1,LinkPhase::addressed},1)&&!reader.read(t,1),"old network invalidates HTTP payload");
}
}
int main(){parsing();integration();std::printf("THERMION_SOFTWARE_HTTP_RESPONSE %u/%u\n",n-failed,n);return failed?1:0;}
