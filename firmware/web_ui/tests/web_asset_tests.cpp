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
    // Independent quality grammar and precedence matrix. Both orderings
    // must give explicit gzip priority over wildcard, irrespective of q.
    constexpr std::string_view valid_q[]{"0","0.","0.0","0.00","0.000","0.001","0.010",
        "0.100","0.999","1","1.","1.0","1.00","1.000"};
    for(std::size_t i=0;i<std::size(valid_q);++i){
        for(std::size_t j=0;j<std::size(valid_q);++j){
            std::string const g="GZip;q="+std::string(valid_q[i]);
            std::string const w="*;Q="+std::string(valid_q[j]);
            auto const expected=i>=5?S::available:S::not_acceptable;
            check(select_web_asset_status(true,g+", "+w)==expected,"explicit priority forward");
            check(select_web_asset_status(true,w+", "+g)==expected,"explicit priority reverse");
            check(select_web_asset_status(true,"identity;q=1, "+w)==
                (j>=5?S::available:S::not_acceptable),"wildcard ignores identity");
            check(select_web_asset_status(true,g+", gzip;q=0")==S::invalid,"gzip duplicate any quality");
            check(select_web_asset_status(true,w+", *;q=1")==S::invalid,"wild duplicate any quality");
        }
    }
    for(unsigned i=0;i<1000;++i){
        std::string v="gzip;q=1.000";
        v[9]=static_cast<char>('0'+i/100);
        v[10]=static_cast<char>('0'+(i/10)%10);
        v[11]=static_cast<char>('0'+i%10);
        check(select_web_asset_status(true,v)==(i?S::invalid:S::available),"one quality grid");
    }
    // Complete header fields, not isolated qvalue strings: comma
    // terminates the qvalue and starts a valid unknown coding.
    for(unsigned i=0;i<256;++i){
        std::string v="gzip;q=0.0";v.push_back(static_cast<char>(i));v+='1';
        bool const digit=i>=static_cast<unsigned>('0')&&i<=static_cast<unsigned>('9');
        auto const expected=digit?S::available:i==static_cast<unsigned>(',')?
            S::not_acceptable:S::invalid;
        bool const ok=select_web_asset_status(true,v)==expected;
        if(!ok)std::printf("zero-leading quality field byte: %u\n",i);
        check(ok,"zero-leading quality byte domain");
        std::string one="gzip;q=1.0";one.push_back(static_cast<char>(i));one+='0';
        auto const one_expected=i==static_cast<unsigned>('0')||i==static_cast<unsigned>(',')?
            S::available:S::invalid;
        bool const one_ok=select_web_asset_status(true,one)==one_expected;
        if(!one_ok)std::printf("one-leading quality field byte: %u\n",i);
        check(one_ok,"one-leading quality byte domain");
    }
    check(select_web_asset_status(true,"gzip;q=0.0,1")==S::not_acceptable,
          "comma starts unknown coding after zero quality");
    check(select_web_asset_status(true,"gzip;q=1.0,0")==S::available,
          "comma starts unknown coding after positive quality");
    check(select_web_asset_status(true,"gzip;q=0.0,")==S::invalid,
          "comma without coding is malformed");
    check(select_web_asset_status(true,"gzip;q=0.0, *;q=1")==S::not_acceptable,
          "explicit zero survives comma and positive wildcard");
    check(select_web_asset_status(true,"gzip;q=1.0, gzip")==S::invalid,
          "comma does not bypass duplicate rejection");
    check(select_web_asset_status(true,"gzip;q=0.0,1; q=2")==S::invalid,
          "unknown coding after comma still validates quality");
    for(auto v:{"gzip, identity;q=0, IDENTITY;q=1","gzip, unknown;q=1.001",
                "gzip, br;q=0.0000","gzip, br;q=0.x","gzip, br;q=1.01"})
        check(select_web_asset_status(true,v)==S::invalid,"late malformed or duplicate invalidates");
    check(select_web_asset_status(true,"gzip, unknown;q=0, unknown;q=1")==S::available,
          "duplicate unknown coding remains accepted");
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
