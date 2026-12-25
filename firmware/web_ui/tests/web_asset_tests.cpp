#include "web_asset.hpp"
#include <array>
#include <cstdio>
#include <limits>
#include <string>
using namespace thm;
int main(){
    unsigned checks=0,failed=0;
    auto check=[&](bool v,char const* label){++checks;if(!v){++failed;std::printf("FAIL %s\n",label);}};
    using S=WebAssetStatus;
    struct Case{bool present;std::string_view field;S expected;};
    constexpr Case cases[]{
        {false,"",S::available},{false,"gzip",S::invalid},{true,"",S::not_acceptable},
        {true," \t",S::not_acceptable},{true,"gzip",S::available},{true,"GZIP;Q=0.001",S::available},
        {true,"gzip;q=0",S::not_acceptable},{true,"br, *;q=0.5",S::available},
        {true,"gzip;q=0, *",S::not_acceptable},{true,"*;q=0, gzip;q=1.000",S::available},
        {true,"identity",S::not_acceptable},{true,"br",S::not_acceptable},
        {true,"gzip;q=1.001",S::invalid},{true,"gzip;q=0.0001",S::invalid},
        {true,"gzip;q=.5",S::invalid},{true,"gzip;q=2",S::invalid},
        {true,"gzip;q=0.",S::not_acceptable},{true,"gzip;q=1.",S::available},
        {true,"gzip;q=0;foo=x",S::invalid},{true,"gzip; x=1",S::invalid},
        {true,"gzip, GZip",S::invalid},{true,"*,*",S::invalid},{true,"identity,identity",S::invalid},
        {true,"gzip,",S::invalid},{true,",gzip",S::invalid},{true,"g zip",S::invalid},
        {true,"gzip\r\n",S::invalid},{true,"gzip;q= 1",S::invalid},
        {true,"gzip; q=0.5",S::available},{true,"gzip ;q=0.5",S::available},
        {true,"gzip;q=00",S::invalid},{true,"gzip;q=-1",S::invalid},
        {true,"gzip;q=0.999",S::available},{true,"gzip;q=1.00",S::available},
        {true,"gzip;q=0,br;q=1",S::not_acceptable}
    };
    for(auto const& c:cases){
        auto r=select_web_asset(c.present,c.field);
        check(r.status==c.expected,"encoding disposition");
        bool good=c.expected==S::available;
        check(good?(!r.body.empty()&&r.body[0]==0x1f&&r.body[1]==0x8b&&r.content_encoding=="gzip"&&r.vary=="Accept-Encoding"&&r.cache_control=="no-store"&&r.content_type=="text/html; charset=utf-8"):
            (r.body.empty()&&r.content_type.empty()&&r.content_encoding.empty()&&r.cache_control.empty()&&r.vary.empty()),"metadata and no body on rejection");
    }
    check(select_web_asset(true,std::string(257,'x')).status==S::invalid,"header capacity");
    std::string many="gzip";for(unsigned i=0;i<16;++i)many+=",x";
    check(select_web_asset(true,many).status==S::invalid,"token capacity");
    std::string exact="gzip";exact.append(252,' ');
    check(select_web_asset(true,exact).status==S::available,"exact header bound");
    std::string tokens="gzip";for(unsigned i=0;i<15;++i)tokens+=",x";
    check(select_web_asset(true,tokens).status==S::available,"exact token bound");
    // All ASCII/non-ASCII byte values in a coding token. A valid unknown
    // coding leaves the explicit gzip entry selected; no signed-char alias.
    for(unsigned i=0;i<256;++i){
        char const c=static_cast<char>(i);
        std::string value="gzip,x";value.push_back(c);value.push_back('x');
        bool const t=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||
            std::string_view("!#$%&'*+-.^_`|~").find(c)!=std::string_view::npos;
        // A comma splits the unknown codings into x,x; still valid.
        check(select_web_asset(true,value).status==((t||c==',')?S::available:S::invalid),"token byte domain");
    }
    // Exact three-digit qvalue grid, no floating-point or locale semantics.
    for(unsigned i=0;i<1000;++i){
        std::string v="gzip;q=0.000";
        v[9]=static_cast<char>('0'+i/100);
        v[10]=static_cast<char>('0'+(i/10)%10);
        v[11]=static_cast<char>('0'+i%10);
        check(select_web_asset(true,v).status==(i?S::available:S::not_acceptable),"qvalue grid");
    }
    auto r=select_web_asset(true,"gzip");
    std::size_t offset=0;
    while(offset<r.body.size()){
        auto chunk=web_asset_chunk(r,offset,std::numeric_limits<std::size_t>::max());
        check(!chunk.empty()&&chunk.size()<=512&&chunk.data()==r.body.data()+offset,"bounded borrowed chunk");
        if(chunk.empty())break;
        offset+=chunk.size();
    }
    check(offset==r.body.size(),"entire representation");
    check(web_asset_chunk(r,0,1).size()==1&&web_asset_chunk(r,r.body.size()-1,512).size()==1,"short range and last byte");
    check(web_asset_chunk(r,offset,1).empty()&&web_asset_chunk(r,std::numeric_limits<std::size_t>::max(),1).empty()&&web_asset_chunk(r,0,0).empty(),"range boundaries");
    auto bad=r;std::array<std::uint8_t,2> foreign{0x1f,0x8b};bad.body=foreign;
    check(web_asset_chunk(bad,0,2).empty(),"foreign representation rejected");
    check(web_asset_chunk(select_web_asset(true,"br"),0,1).empty(),"no rejected body");
    std::printf("THERMION_WEB_ASSET_CHECKS %u/%u\n",checks-failed,checks);
    return failed?1:0;
}
