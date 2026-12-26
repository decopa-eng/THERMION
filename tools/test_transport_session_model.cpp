#include "offline/transport_session_model.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm::offline;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
void exercise(Lane lane){
    using R=Result;
    Session model(lane,8);
    Token a{lane,1,1,1},b{lane,1,1,2},c{lane,2,2,1};
    check(model.begin(1,1,10,0)==R::refused,"no link");
    check(model.link(1,true,0)==R::accepted,"link");
    check(model.begin(1,1,10,0)==R::accepted,"session");
    check(model.begin(1,2,11,0)==R::refused,"no replacement");
    check(model.start(a,9,5,0)==R::refused,"bound");
    check(model.start(a,4,11,0)==R::refused,"session expiry cap");
    check(model.start(a,4,5,0)==R::accepted,"operation");
    check(model.start(b,4,5,0)==R::refused,"backpressure");
    check(model.consume(a,0)==R::refused,"partial not consumed");
    check(model.notify(a,true,0)==R::refused,"notification not consumption");
    check(model.fragment(a,0,2,false,false,1)==R::accepted&&model.received()==2,"partial metadata");
    check(model.fragment(b,2,2,true,true,1)==R::refused&&model.received()==2,"foreign operation no mutation");
    check(model.fragment(a,2,2,true,true,1)==R::complete,"validated completion");
    check(model.consume(a,1)==R::consumed,"single consumption");
    check(model.consume(a,1)==R::refused,"duplicate consumption");
    check(model.notify(a,false,1)==R::notification_failed&&model.phase()==Phase::idle,"error after consumption retires");
    check(model.notify(a,true,1)==R::refused,"late success cannot revive");
    check(model.start(a,4,5,1)==R::refused,"retired id not reused");
    check(model.start(b,4,5,1)==R::accepted,"new operation");
    check(model.fragment(a,0,4,true,true,1)==R::refused&&model.received()==0,"retired callback not new operation");
    check(model.fragment(b,1,1,false,false,1)==R::retired,"out of order retires");
    check(model.cancel(b,1)==R::refused,"no double cancel");
    check(model.link(1,false,1)==R::accepted,"disconnect");
    check(model.link(1,true,1)==R::refused,"same generation no revival");
    check(model.link(2,true,1)==R::accepted,"new link");
    check(model.begin(2,1,10,1)==R::refused,"old session no renewal");
    check(model.begin(2,2,10,1)==R::accepted,"new session");
    check(model.start(c,8,5,1)==R::accepted,"exact size limit");
    auto wrong=c;wrong.lane=lane==Lane::http?Lane::mqtt:Lane::http;
    check(model.fragment(wrong,0,8,true,true,2)==R::refused,"cross protocol token");
    check(model.fragment(c,0,8,true,true,5)==R::refused&&model.phase()==Phase::idle,"exclusive operation expiry");
    c.operation=2;
    check(model.start(c,1,9,5)==R::accepted,"next id");
    check(model.fragment(c,0,1,true,false,5)==R::retired,"validation failure");
    c.operation=3;
    check(model.start(c,2,9,5)==R::accepted,"third id");
    check(model.fragment(c,0,1,true,true,5)==R::retired,"premature final");
    c.operation=4;
    check(model.start(c,2,9,5)==R::accepted,"fourth id");
    check(model.fragment(c,0,std::numeric_limits<std::size_t>::max(),true,true,5)==R::retired,"overflow length");
    c.operation=5;
    check(model.start(c,2,9,5)==R::accepted,"fifth id");
    check(model.cancel(c,5)==R::retired&&model.cancel(c,5)==R::refused,"cancel exactly once");
    c.operation=6;
    check(model.start(c,2,9,5)==R::accepted,"sixth id");
    check(model.fragment(c,0,2,false,false,5)==R::retired,"missing final flag");
    c.operation=7;
    check(model.start(c,2,9,5)==R::accepted,"seventh id");
    check(model.fragment(c,0,0,false,false,5)==R::retired,"zero fragment");
    c.operation=8;
    check(model.start(c,2,9,5)==R::accepted,"eighth id");
    check(model.fragment(c,0,1,false,true,5)==R::retired,"partial validation not completion");
    check(model.end(1,1,5)==R::refused,"late end");
    check(model.end(2,2,5)==R::retired,"end");
    check(model.begin(2,2,10,5)==R::refused,"end no reuse");
    check(model.begin(2,3,10,5)==R::accepted,"new explicit session");
    c.session=3;c.operation=1;
    check(model.start(c,1,10,5)==R::accepted,"session bound operation");
    check(model.fragment(c,0,1,true,true,10)==R::refused&&model.phase()==Phase::idle,"session expiry retires");
    check(model.begin(2,4,20,10)==R::accepted,"new session after expiry");
    check(model.link(3,true,9)==R::refused&&model.terminal(),"clock regression sticky");
    check(model.link(4,true,11)==R::refused,"new generation no clock recovery");
}
constexpr bool boundary(){
    using R=Result;
    constexpr auto top=std::numeric_limits<Tick>::max();
    Session s(Lane::http,1);
    Token t{Lane::http,top,top,top};
    return s.link(top,true,top-1)==R::accepted&&s.begin(top,top,top,top-1)==R::accepted&&
        s.start(t,1,top,top-1)==R::accepted&&s.fragment(t,0,1,true,true,top-1)==R::complete&&
        s.consume(t,top-1)==R::consumed&&s.notify(t,true,top-1)==R::notified&&
        s.start(t,1,top,top-1)==R::refused&&s.link(1,true,top)==R::refused;
}
static_assert(boundary());
static_assert(!std::is_copy_constructible_v<Session>);
}
int main(){
    exercise(Lane::http);exercise(Lane::mqtt);exercise(Lane::websocket);
    check(boundary(),"upper integer boundary");
    Session invalid(static_cast<Lane>(255),8),zero(Lane::http,0),missing(Lane::mqtt,8);
    check(invalid.terminal()&&zero.terminal(),"invalid construction");
    check(missing.link(1,true,{})==Result::refused&&missing.terminal(),"missing time terminal");
    std::printf("THERMION_OFFLINE_SESSION_MODEL %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
