#include "sacp_stream.hpp"
#include <algorithm>
#include <cstdio>
#include <limits>
#include <type_traits>

using namespace thm::printer_mock;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* label){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr Session session{1,11,12,13,14};
constexpr auto waiting=StreamState::waiting,ready=StreamState::ready,retired=StreamState::retired;
constexpr std::array<std::uint8_t,16> frame{0xaa,0x55,0x09,0,1,0,0x6e,1,1,0x34,0x12,0xfe,0xfd,0x42,0xac,0xcb};
constexpr auto maximum=[]{
    std::array<std::uint8_t,sacp_frame_cap> a{};
    a[0]=0xaa;a[1]=0x55;a[3]=4;a[4]=1;a[6]=0x63;
    a[a.size()-2]=0xff;a.back()=0xff;return a;
}();
template<std::size_t N> void splits(std::array<std::uint8_t,N> const& bytes){
    for(std::size_t split=0;split<=N;++split){
        SacpStream s;check(s.begin(session,10,5),"start");
        auto r=s.feed(session,std::span(bytes).first(split),10);
        check(r.consumed==split&&r.state==(split==N?ready:waiting),"first split");
        r=s.feed(session,std::span(bytes).subspan(split),11);
        check(r.consumed==N-split&&r.state==ready,"second split");
        std::array<std::uint8_t,N+1> out{};out.fill(0x99);
        check(!s.take(session,std::span(out).first(N-1),11)&&
              std::all_of(out.begin(),out.end(),[](auto b){return b==0x99;}),"small output untouched");
        auto n=s.take(session,out,12);
        check(n==N&&std::equal(bytes.begin(),bytes.end(),out.begin())&&out.back()==0x99,"exact one frame");
        check(!s.take(session,out,12),"consumed once");
    }
}
}
int main(){
    static_assert(!std::is_copy_constructible_v<SacpStream>);
    static_assert(!std::is_move_constructible_v<SacpStream>);
    check(inspect_sacp(maximum).status==SacpFrameStatus::decoded,"maximum fixed vector");
    splits(frame);splits(maximum);
    SacpStream s;check(s.begin(session,10,20),"bytewise begin");
    for(std::size_t i=0;i<frame.size();++i){
        auto r=s.feed(session,std::span(frame).subspan(i,1),10+i);
        check(r.consumed==1&&r.state==(i+1==frame.size()?ready:waiting),"bytewise");
    }
    std::array<std::uint8_t,16> out{};
    check(s.take(session,out,26)==frame.size()&&out==frame,"bytewise exact");
    std::array<std::uint8_t,32> combined{};
    std::copy(frame.begin(),frame.end(),combined.begin());
    std::copy(frame.begin(),frame.end(),combined.begin()+16);
    auto r=s.feed(session,combined,26);
    check(r.consumed==16&&r.state==ready,"stop at frame boundary");
    r=s.feed(session,std::span(combined).subspan(16),26);
    check(r.consumed==0&&r.state==ready,"backpressure");
    check(s.take(session,out,26)==16,"first coalesced frame");
    r=s.feed(session,std::span(combined).subspan(16),26);
    check(r.consumed==16&&r.state==ready&&s.take(session,out,26)==16,"second coalesced frame");
    for(std::size_t i=0;i<frame.size();++i){
        SacpStream a;check(a.begin(session,10,5),"mutation begin");
        auto bad=frame;bad[i]^=1;
        r=a.feed(session,bad,10);
        check(r.state==retired&&r.consumed==(i<7?7U:16U),"bad frame retires");
        out.fill(0x99);
        check(!a.take(session,out,10)&&out[0]==0x99,"no corrupt output");
        check(a.feed(session,frame,10).state==StreamState::ignored,"no resync");
    }
    for(std::size_t size=1;size<=frame.size();++size){
        SacpStream a;check(a.begin(session,10,5),"expiry begin");
        r=a.feed(session,std::span(frame).first(size),10);
        check(r.consumed==size,"prefix received");
        check(a.poll(session,14)==(size==frame.size()?ready:waiting),"before exclusive deadline");
        check(a.poll(session,15)==retired,"partial or ready expires");
        check(!a.take(session,out,15)&&!a.begin(session,15,5),"expired no replay");
    }
    SacpStream a;check(a.begin(session,10,5),"deadline fixed");
    check(a.feed(session,std::span(frame).first(1),10).state==waiting,"first byte");
    check(a.feed(session,std::span(frame).subspan(1,1),14).state==waiting,"later byte");
    check(a.feed(session,std::span(frame).subspan(2),15).state==retired,"no deadline extension");
    auto next=session;next.generation=2;
    check(a.begin(next,15,5),"new generation");
    check(a.feed(session,frame,1).state==StreamState::ignored,"old clock low ignored");
    check(a.feed(session,frame,99).state==StreamState::ignored,"old clock high ignored");
    check(a.feed(next,{},15).state==waiting,"empty does not start timeout");
    check(a.poll(next,100)==waiting,"idle no partial deadline");
    check(a.feed(next,frame,100).state==ready,"new frame");
    check(!a.take(session,out,99),"old take ignored");
    check(a.take(next,out,100)==16,"new frame intact");
    check(a.poll(next,99)==retired,"local clock regression");
    auto const max=std::numeric_limits<std::uint64_t>::max();
    SacpStream b;check(b.begin(session,max-1,2),"overflow setup");
    check(b.feed(session,frame,max-1).state==retired,"deadline overflow rejected");
    SacpStream c;check(c.begin(session,max-1,1),"exact maximum deadline");
    check(c.feed(session,frame,max-1).state==ready&&c.take(session,out,max-1)==16,"no wrap");
    SacpStream d;check(!d.begin(session,0,0),"zero timeout");
    auto wrong=session;wrong.peer=0;check(!d.begin(wrong,0,1),"unknown peer");
    check(d.begin(session,0,1),"valid scope");
    check(!d.begin(next,0,1),"no replacement while active");
    d.retire();check(!d.begin(session,0,1)&&d.begin(next,0,1),"retire preserves generation floor");
    std::printf("THERMION_SACP_STREAM_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
