#include "offline/bounded_session_payload.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm::offline;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr std::array<std::uint8_t,4> first{0,255,7,42};
constexpr std::array<std::uint8_t,2> last{9,0};
constexpr std::array<std::uint8_t,1> small{3};
using R=Result;
using Model=BoundedSessionPayload<6>;
void exercise(Lane lane){
    Model m(lane);Token a{lane,1,1,1},b{lane,1,1,2},c{lane,2,2,1};
    check(m.start(a,6,10,0)==R::refused,"no session");
    check(m.link(1,true,0)==R::accepted,"link");
    check(m.begin(1,1,20,0)==R::accepted,"begin");
    check(m.start(a,7,10,0)==R::refused,"over capacity");
    check(m.start(a,6,10,0)==R::accepted,"exact capacity");
    check(m.fragment(a,0,first,false,0)==R::accepted,"first bytes");
    check(!m.take(a,0),"partial no transfer");
    check(m.fragment(b,4,last,true,0)==R::refused,"foreign fragment");
    check(m.fragment(a,4,last,true,1)==R::complete,"complete assembly");
    auto p=m.take(a,1);
    check(p&&p->identity==a&&p->size==6&&p->bytes==std::array<std::uint8_t,6>{0,255,7,42,9,0},"exact bytes including NUL");
    check(!m.take(a,1),"duplicate transfer");
    check(m.start(b,1,10,1)==R::refused,"consumed waits retirement");
    check(m.notify(a,false,1)==R::notification_failed,"notify failure retires");
    check(m.start(b,1,10,1)==R::accepted,"new short");
    check(m.fragment(a,0,small,true,1)==R::refused,"late prior fragment");
    check(m.fragment(b,0,small,true,1)==R::complete,"short complete");
    auto q=m.take(b,1);
    check(q&&q->size==1&&q->bytes==std::array<std::uint8_t,6>{3,0,0,0,0,0},"no previous tail");
    check(p&&p->bytes[1]==255,"previous copy independent");
    check(m.notify(b,true,1)==R::notified,"notify success");
    b.operation=3;check(m.start(b,6,10,1)==R::accepted,"third");
    check(m.fragment(b,0,first,false,1)==R::accepted,"partial before disconnect");
    check(m.link(1,false,1)==R::accepted,"disconnect");
    check(!m.take(b,1),"retired partial inaccessible");
    check(m.link(1,true,1)==R::refused,"no same-link revival");
    check(m.link(2,true,1)==R::accepted,"new link");
    check(m.begin(2,2,20,1)==R::accepted,"new session");
    check(m.start(c,2,10,1)==R::accepted,"new operation");
    check(m.fragment(b,4,last,true,1)==R::refused,"late old session");
    check(m.fragment(c,0,last,true,1)==R::complete,"new payload");
    q=m.take(c,1);
    check(q&&q->bytes==std::array<std::uint8_t,6>{9,0,0,0,0,0},"no partial carry");
    check(m.cancel(c,1)==R::retired,"cancel consumed");
    c.operation=2;check(m.start(c,6,10,1)==R::accepted,"malformed case");
    check(m.fragment(c,0,first,false,1)==R::accepted,"partial");
    check(m.fragment(c,std::numeric_limits<std::size_t>::max(),last,true,1)==R::retired,"offset overflow rejected");
    check(!m.take(c,1),"malformed no transfer");
    c.operation=3;check(m.start(c,1,10,1)==R::accepted,"fresh after rejection");
    check(m.fragment(c,0,small,true,1)==R::complete,"complete");
    check(!m.take(c,10),"exclusive expiry no transfer");
    c.operation=4;check(m.start(c,1,19,10)==R::accepted,"fresh after expiry");
    check(m.fragment(c,0,small,true,10)==R::complete,"complete after expiry");
    q=m.take(c,10);check(q&&q->bytes==std::array<std::uint8_t,6>{3,0,0,0,0,0},"clean tail after expiry");
    check(m.notify(c,true,10)==R::notified,"retire");
    c.operation=5;check(m.start(c,2,19,10)==R::accepted,"clock regression case");
    check(m.fragment(c,0,last,true,10)==R::complete,"complete");
    check(!m.take(c,9),"regression rejects complete");
    check(m.link(3,true,11)==R::refused,"clock terminal");
}
constexpr bool boundary(){
    BoundedSessionPayload<1> m(Lane::http);
    Token t{Lane::http,1,1,1};
    return m.link(1,true,0)==R::accepted&&m.begin(1,1,2,0)==R::accepted&&m.start(t,1,2,0)==R::accepted&&
        m.fragment(t,0,small,true,0)==R::complete&&m.take(t,0)->bytes[0]==3&&!m.take(t,0);
}
static_assert(boundary());
static_assert(!std::is_copy_constructible_v<Model>);
}
int main(){
    exercise(Lane::http);exercise(Lane::mqtt);exercise(Lane::websocket);
    check(boundary(),"constexpr boundary");
    std::printf("THERMION_OFFLINE_BOUNDED_PAYLOAD %u/%u\n",n-failed,n);
    return failed?1:0;
}
