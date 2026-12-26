#include "sacp_bed_request.hpp"
#include "sacp_stream.hpp"
#include <cstdio>
#include <limits>

using namespace thm::printer_mock;
namespace {
unsigned checks{},failures{};
void check(bool v,char const* label){++checks;if(!v){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr Session session{1,71,72,73,74};
constexpr BedScope j1{session,SnapmakerFamily::j1,BedLayout::j1_single,Evidence::verified,5,{0,0}};
constexpr BedScope dual{session,SnapmakerFamily::artisan,BedLayout::artisan_dual,Evidence::verified,5,{0,1}};
// Deliberately synthetic business IDs, not a device command inventory.
constexpr BedRoute route{0,1,0xfe,0xfd,Evidence::verified};
constexpr auto observed=BedRequestStatus::observed,retired=BedRequestStatus::retired;
void seal(std::span<std::uint8_t> bytes){
    unsigned crc=0;
    for(auto b:bytes.first(6)){
        crc^=b;
        for(unsigned k=0;k<8;++k)crc=((crc<<1U)&255U)^((crc&128U)?7U:0U);
    }
    bytes[6]=static_cast<std::uint8_t>(crc);
    std::uint64_t total=0;
    for(std::size_t n=7;n<bytes.size()-2;++n)
        total+=std::uint64_t{bytes[n]}*(((n-7)%2==0&&n+1<bytes.size()-2)?256U:1U);
    auto const sum=total?1U+(total-1U)%65535U:0U;
    auto const trailer=65535U-sum;
    bytes[bytes.size()-2]=static_cast<std::uint8_t>(trailer&255U);
    bytes.back()=static_cast<std::uint8_t>(trailer>>8U);
}
template<std::size_t N> auto frame(std::array<std::uint8_t,N> const& body,std::uint16_t seq=7){
    std::array<std::uint8_t,N+15> raw{};
    raw[0]=0xaa;raw[1]=0x55;raw[2]=static_cast<std::uint8_t>(N+8);
    raw[4]=1;raw[7]=1;raw[8]=1;raw[9]=static_cast<std::uint8_t>(seq);
    raw[10]=static_cast<std::uint8_t>(seq>>8U);raw[11]=0xfe;raw[12]=0xfd;
    for(std::size_t i=0;i<N;++i)raw[13+i]=body[i];
    seal(raw);return raw;
}
constexpr std::array<std::uint8_t,10> single{0,5,1,0,0x23,0x62,0,0,0xff,0xff};
constexpr std::array<std::uint8_t,18> two{0,5,2,0,0,0,0,0,0,0,1,0x1e,0xfb,0xff,0xff,0,0x80,7};
template<std::size_t N> void chain(BedScope const& scope,std::array<std::uint8_t,N> const& raw){
    for(std::size_t split=0;split<=N;++split){
        SacpStream stream;BedRequestOwner owner;
        check(stream.begin(session,10,5)&&owner.begin(scope,route,10),"chain begin");
        check(owner.expect(session,7,10,5),"pending");
        auto a=stream.feed(session,std::span(raw).first(split),10);
        check(a.consumed==split,"first part");
        a=stream.feed(session,std::span(raw).subspan(split),11);
        check(a.state==StreamState::ready&&a.consumed==N-split,"complete frame");
        std::array<std::uint8_t,N> out{};
        check(stream.take(session,out,11)==N&&out==raw,"stream exact bytes");
        auto const r=owner.receive(session,out,11);
        check(r.status==observed&&r.observation&&r.observation->result==BedResult::decoded,"correlated decode");
        if(scope.layout==BedLayout::j1_single)
            check(r.observation&&r.observation->zones[0]==BedZone{0,25123,-1},"J1 interpretation");
        else check(r.observation&&r.observation->count==2&&r.observation->zones[1]==BedZone{1,-1250,32768},"Artisan interpretation");
        check(owner.receive(session,out,11).status==BedRequestStatus::idle,"once only");
    }
}
}
int main(){
    auto const raw=frame(single);chain(j1,raw);chain(dual,frame(two));
    for(unsigned mode=0;mode<9;++mode){
        BedRequestOwner o;check(o.begin(j1,route,10)&&o.expect(session,7,10,5),"mutation setup");
        auto p=raw;
        switch(mode){
            case 0:p[5]=2;break;
            case 1:p[7]=2;break;
            case 2:p[8]=0;break;
            case 3:p[9]=8;break;
            case 4:p[11]=1;break;
            case 5:p[12]=1;break;
            case 6:p[14]=6;break;
            case 7:p[15]=2;break;
            case 8:p[13]=1;break;
        }
        seal(p);
        auto const r=o.receive(session,p,11);
        check(r.status==(mode==8?BedRequestStatus::remote_error:retired)&&!r.observation,"valid checksum wrong context rejected");
        check(o.poll(session,11)==BedRequestStatus::ignored,"retired");
    }
    for(std::size_t n=0;n<raw.size();++n){
        BedRequestOwner o;check(o.begin(j1,route,10)&&o.expect(session,7,10,5),"prefix setup");
        auto const r=o.receive(session,std::span(raw).first(n),11);
        check(r.status==retired&&!r.observation,"incomplete rejected");
    }
    BedRequestOwner o;check(o.begin(j1,route,10),"begin");
    check(!o.expect(session,0,10,5)&&!o.expect(session,7,10,0),"invalid request");
    check(o.expect(session,7,10,5)&&!o.expect(session,8,11,5),"one pending");
    auto old=session;old.generation=2;
    check(o.receive(old,raw,1).status==BedRequestStatus::ignored,"unrelated low tick");
    check(o.receive(old,raw,99).status==BedRequestStatus::ignored,"unrelated high tick");
    check(o.receive(session,raw,14).status==observed,"current intact");
    check(!o.expect(session,7,14,5)&&o.expect(session,8,14,5),"no sequence reuse");
    check(o.receive(session,raw,15).status==retired,"old response cannot satisfy new request");
    check(!o.begin(j1,route,15),"generation not reused");
    auto next=j1;next.session=old;check(o.begin(next,route,15),"fresh generation");
    check(o.expect(old,65535,15,1),"maximum sequence");
    check(o.receive(old,frame(single,65535),15).status==observed&&!o.expect(old,1,15,1),"no sequence wrap");
    o.retire();
    BedRequestOwner t;check(t.begin(j1,route,10)&&t.expect(session,7,10,5),"deadline begin");
    check(t.receive(session,raw,15).status==retired,"exclusive deadline");
    BedRequestOwner c;check(c.begin(j1,route,10)&&c.expect(session,7,11,5),"clock begin");
    check(c.receive(session,raw,10).status==retired,"clock regression");
    auto const max=std::numeric_limits<std::uint64_t>::max();
    BedRequestOwner b;check(b.begin(j1,route,max-1),"overflow begin");
    check(!b.expect(session,7,max-1,2)&&b.expect(session,7,max-1,1),"overflow rejected");
    check(b.receive(session,raw,max-1).status==observed,"maximum deadline");
    BedRequestOwner e;auto invalid=route;invalid.qualified=Evidence::unknown;
    check(!e.begin(j1,invalid,10),"unqualified route");
    invalid=route;invalid.remote=invalid.local;check(!e.begin(j1,invalid,10),"same endpoint");
    auto wrong=j1;wrong.family=SnapmakerFamily::original;
    check(!e.begin(wrong,route,10),"unsupported model");
    check(e.begin(j1,route,10)&&e.expect(session,7,10,5),"empty payload setup");
    check(e.receive(session,frame(std::array<std::uint8_t,0>{}),11).status==retired,"missing result");
    // Two independent owners: neither a complete frame nor a live request
    // extends the other owner's lifetime. Composition must propagate loss.
    for(bool stream_first:{false,true}){
        SacpStream stream;BedRequestOwner request;
        check(stream.begin(session,10,stream_first?2:5)&&request.begin(j1,route,10),
              "independent deadline setup");
        check(request.expect(session,7,10,stream_first?5:2),"independent request deadline");
        check(stream.feed(session,raw,10).state==StreamState::ready,"frame ready before expiry");
        std::array<std::uint8_t,raw.size()> output{};output.fill(0x99);
        if(stream_first){
            check(!stream.take(session,output,12)&&output.front()==0x99&&output.back()==0x99,
                  "expired stream cannot publish frame");
            check(request.poll(session,12)==BedRequestStatus::pending,
                  "stream expiry is not implicit request notification");
            request.retire(); // explicit serialized composition loss handoff
        }else{
            check(stream.take(session,output,12)==raw.size()&&output==raw,
                  "live stream can produce historical copy");
            auto const result=request.receive(session,output,12);
            check(result.status==retired&&!result.observation,"expired request rejects complete frame");
            stream.retire(); // explicit serialized composition loss handoff
        }
        check(stream.poll(session,12)==StreamState::ignored&&
              request.poll(session,12)==BedRequestStatus::ignored,"both owners retired");
        check(!stream.begin(session,12,5)&&!request.begin(j1,route,12),"old generation cannot reopen");
        auto replacement=j1;replacement.session.generation=2;
        auto const& current=replacement.session;
        check(stream.begin(current,12,5)&&request.begin(replacement,route,12)&&
              request.expect(current,7,12,5),"new generation admits fresh request");
        check(stream.feed(session,raw,99).state==StreamState::ignored&&
              request.receive(session,raw,99).status==BedRequestStatus::ignored,
              "old labelled callbacks cannot advance new session");
        check(stream.feed(current,raw,12).state==StreamState::ready&&
              stream.take(current,output,12)==raw.size(),"new labelled fixture frame");
        auto const result=request.receive(current,output,12);
        check(result.status==observed&&result.observation&&
              result.observation->zones[0]==BedZone{0,25123,-1},"new generation exact observation");
    }
    // A corrupted fragmented frame must not complete a pending request.
    {
        SacpStream stream;BedRequestOwner request;
        check(stream.begin(session,10,5)&&request.begin(j1,route,10)&&
              request.expect(session,7,10,5),"fragment corruption setup");
        auto bad=raw;bad.back()^=1;
        check(stream.feed(session,std::span(bad).first(7),10).state==StreamState::waiting,
              "valid prefix alone not complete");
        check(stream.feed(session,std::span(bad).subspan(7),11).state==StreamState::retired,
              "invalid final checksum retires stream");
        std::array<std::uint8_t,raw.size()> output{};output.fill(0x99);
        check(!stream.take(session,output,11)&&output.front()==0x99&&output.back()==0x99,
              "corrupted suffix publishes nothing");
        request.retire(); // caller explicitly propagates stream loss
        auto const result=request.receive(session,raw,11);
        check(result.status==BedRequestStatus::ignored&&!result.observation,
              "late valid frame cannot repair retired request");
        check(!stream.begin(session,11,5)&&!request.begin(j1,route,11),"no same-generation recovery");
    }
    std::printf("THERMION_SACP_BED_REQUEST_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
