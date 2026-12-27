#include "thm/protocol_messages.hpp"
#include "thm/network_session_owner.hpp"
#include "thm/network_status_owner.hpp"
#include <cstdio>
using namespace thm::candidate;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using L=TransportLane;using R=SessionResult;
SessionPayload packet(L lane,std::initializer_list<std::uint8_t> bytes){
    SessionPayload p{{lane,{1,1},1,1},bytes.size(),{}};
    std::size_t i{};for(auto b:bytes)p.bytes[i++]=b;return p;
}
void mqtt(){
    auto p=packet(L::mqtt,{0x30,5,0,1,'t','{','}'});
    auto m=parse_mqtt_publish(p,"t");
    check(m&&m->token==p.token&&m->size==2&&m->body[0]=='{'&&m->body[1]=='}'&&m->body[2]==0,"MQTT body");
    for(unsigned b=0;b<256;++b){auto q=p;q.bytes[0]=static_cast<std::uint8_t>(b);check(parse_mqtt_publish(q,"t").has_value()==(b==0x30),"MQTT flags");}
    for(std::size_t i=0;i<p.size;++i){auto q=p;q.size=i;check(!parse_mqtt_publish(q,"t"),"MQTT truncation");}
    for(auto topic:{"","x","+","#","t/"," t","t\n"})check(!parse_mqtt_publish(p,topic),"topic refusal");
    for(auto b:{0U,4U,6U,127U,128U,255U}){auto q=p;q.bytes[1]=static_cast<std::uint8_t>(b);check(!parse_mqtt_publish(q,"t"),"remaining length mismatch");}
    auto q=p;q.bytes[2]=1;check(!parse_mqtt_publish(q,"t"),"topic length overflow");
    q=p;q.size=5;q.bytes[1]=3;check(!parse_mqtt_publish(q,"t"),"empty body");
    q=packet(L::mqtt,{0x30,0x85,0,0,1,'t','{','}'});check(!parse_mqtt_publish(q,"t"),"noncanonical remaining length");
    q=packet(L::mqtt,{0x30,0x80,0x80,0,0,1,'t'});check(!parse_mqtt_publish(q,"t"),"excess length bytes");
    q=p;q.token.lane=L::http;check(!parse_mqtt_publish(q,"t"),"wrong MQTT lane");
    q=p;q.token.session=0;check(!parse_mqtt_publish(q,"t"),"missing MQTT session");
    q=p;q.size=257;check(!parse_mqtt_publish(q,"t"),"MQTT oversized metadata");
    q=packet(L::mqtt,{0x30,0xfd,1,0,1,'t'});q.size=256;for(std::size_t i=6;i<q.size;++i)q.bytes[i]='x';
    m=parse_mqtt_publish(q,"t");check(m&&m->size==250,"MQTT exact capacity");
}
void websocket(){
    auto p=packet(L::websocket,{0x81,2,'{','}'});
    auto m=parse_websocket_text(p);check(m&&m->size==2&&m->body[0]=='{'&&m->body[1]=='}'&&m->body[2]==0,"WS body");
    for(unsigned b=0;b<256;++b){auto q=p;q.bytes[0]=static_cast<std::uint8_t>(b);check(parse_websocket_text(q).has_value()==(b==0x81),"WS flags");}
    for(std::size_t i=0;i<p.size;++i){auto q=p;q.size=i;check(!parse_websocket_text(q),"WS truncation");}
    for(auto b:{0U,1U,3U,125U,126U,127U,130U,255U}){auto q=p;q.bytes[1]=static_cast<std::uint8_t>(b);check(!parse_websocket_text(q),"WS length or mask");}
    for(auto q:{packet(L::websocket,{0x81,2,0xc0,0x80}),packet(L::websocket,{0x81,1,0x80}),packet(L::websocket,{0x81,3,0xed,0xa0,0x80}),packet(L::websocket,{0x81,4,0xf4,0x90,0x80,0x80}),packet(L::websocket,{0x81,2,0xe2,0x82}),packet(L::websocket,{0x81,2,0xc2,'x'}),packet(L::websocket,{0x81,3,0xe0,0x80,0x80}),packet(L::websocket,{0x81,4,0xf0,0x80,0x80,0x80})})check(!parse_websocket_text(q),"invalid UTF8");
    for(auto q:{packet(L::websocket,{0x81,2,0xc2,0x80}),packet(L::websocket,{0x81,3,0xe2,0x82,0xac}),packet(L::websocket,{0x81,4,0xf4,0x8f,0xbf,0xbf})})check(parse_websocket_text(q).has_value(),"valid UTF8");
    auto q=packet(L::websocket,{0x81,126,0,2,'{','}'});check(!parse_websocket_text(q),"noncanonical extended length");
    q=packet(L::websocket,{0x81,126,0,252});q.size=256;for(std::size_t i=4;i<q.size;++i)q.bytes[i]='x';
    m=parse_websocket_text(q);check(m&&m->size==252,"WS exact capacity");
    q.size=257;check(!parse_websocket_text(q),"WS capacity plus one");
    q=p;q.token.network.link=0;check(!parse_websocket_text(q),"missing WS identity");
    q=p;q.token.lane=L::mqtt;check(!parse_websocket_text(q),"wrong WS lane");
}
template<L lane> void integration(){
    NetworkStatusOwner wifi(10);NetworkSessionOwner<lane> owner(wifi.port());
    auto p=lane==L::mqtt?packet(lane,{0x30,5,0,1,'t','{','}'}):packet(lane,{0x81,2,'{','}'});
    auto t=p.token;
    MqttMessageReader mqtt_reader(SessionConsumer::bambu,owner.port());
    WebSocketMessageReader ws_reader(SessionConsumer::klipper,owner.port());
    auto read=[&](SessionToken id,NetworkTick now){if constexpr(lane==L::mqtt)return mqtt_reader.read(id,"t",now);else return ws_reader.read(id,now);};
    auto send=[&](){return owner.start(t,p.size,5,0)==R::accepted&&owner.fragment(t,0,std::span(p.bytes).first(p.size),true,0)==R::complete;};
    check(wifi.submit({t.network,1,0,LinkPhase::addressed},0)&&owner.begin(t.network,1,10,0)==R::accepted,"live session");
    check(send(),"complete message");check(read(t,0).has_value()&&!read(t,0),"single consumption");
    check(owner.notify(t,true,0)==R::notified,"notification separate");
    ++t.operation;p.bytes[0]=0;check(send()&&!read(t,0)&&!read(t,0),"invalid message consumed once");
    check(owner.notify(t,false,0)==R::notification_failed,"failure retirement");
    ++t.operation;p.bytes[0]=lane==L::mqtt?0x30:0x81;check(send(),"ready before IP change");
    check(wifi.submit({{1,2},2,1,LinkPhase::addressed},1)&&!read(t,1),"old IP refused");
}
}
int main(){mqtt();websocket();integration<L::mqtt>();integration<L::websocket>();std::printf("THERMION_SOFTWARE_PROTOCOL_MESSAGES %u/%u\n",n-failed,n);return failed?1:0;}
