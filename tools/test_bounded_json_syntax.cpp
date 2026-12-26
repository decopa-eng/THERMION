#include "offline/bounded_json_syntax.hpp"
#include "offline/bounded_session_payload.hpp"
#include <cstdio>
using namespace thm::offline;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using J=JsonSyntax;
constexpr J parse(std::string_view s){return BoundedJsonSyntax::validate(s,128,8,32);}
static_assert(parse(R"({"a":[1,true,null]})")==J::valid);
static_assert(parse(R"("\uD800")")==J::malformed);
static_assert(BoundedJsonSyntax::validate("[[]]",4,1,8)==J::depth_limit);
static_assert(BoundedJsonSyntax::validate("[]",2,1,1)==J::valid);
void examples(){
    constexpr std::string_view good[]={
        "null","true","false","0","-0","1","-123","0.1","1e9","1E-9","1e+9","-1.25e-9",
        " \t\r\n[] ","{}","[[],{}]",R"({"a":1,"b":[true,false,null]})",
        R"("")",R"("\"\\\/\b\f\n\r\t")",R"("\u0000")",R"("\uD800\uDC00")",R"("\uDBFF\uDFFF")",
        R"("\u00E9")","\"\xc2\xa2\"","\"\xe2\x82\xac\"","\"\xf0\x9f\x98\x80\"",
        "\"\xf4\x8f\xbf\xbf\"",R"({"a":1,"a":2})"
    };
    for(auto s:good)check(parse(s)==J::valid,"valid syntax");
    constexpr std::string_view bad[]={
        ""," ","nul","True","NaN","Infinity","-","--1","+1","01","-01",".1","1.","1e","1e+","1e-",
        "1e+-2","1 2","nullx","{}[]","[","{","[1,]","[,1]","[1 2]","{,}","{\"a\":}","{\"a\" 1}",
        "{\"a\":1,}","{a:1}","{\"a\":1 \"b\":2}","\"","\"abc","\"\n\"","\"\\q\"","\"\\u12\"",
        R"("\uG000")",R"("\uDC00")",R"("\uD800\u0000")",R"("\uD800x")",R"("\uD800\uD800")",
        "\"\x80\"","\"\xc0\x80\"","\"\xc2\"","\"\xe0\x80\x80\"","\"\xed\xa0\x80\"",
        "\"\xf0\x80\x80\x80\"","\"\xf4\x90\x80\x80\"","\"\xf5\x80\x80\x80\"","\"\xe2\x28\xa1\"",
        "\"\xff\"","\xef\xbb\xbf{}","//comment\n{}","[1/*x*/]"
    };
    for(auto s:bad)check(parse(s)==J::malformed,"malformed syntax");
    check(parse(std::string_view("\"a\0b\"",5))==J::malformed,"embedded raw NUL");
    check(BoundedJsonSyntax::validate("true",3,1,1)==J::byte_limit,"byte limit");
    check(BoundedJsonSyntax::validate("true",4,0,1)==J::valid,"exact bytes scalar depth zero");
    check(BoundedJsonSyntax::validate("{}",2,0,1)==J::depth_limit,"no containers");
    check(BoundedJsonSyntax::validate("[[]]",4,2,2)==J::valid,"exact depth");
    check(BoundedJsonSyntax::validate("[[]]",4,1,2)==J::depth_limit,"depth over");
    check(BoundedJsonSyntax::validate(R"({"a":1})",7,1,3)==J::valid,"key token exact");
    check(BoundedJsonSyntax::validate(R"({"a":1})",7,1,2)==J::token_limit,"key token over");
    check(BoundedJsonSyntax::validate("true",4,17,1)==J::invalid_limits,"depth hard ceiling");
    check(BoundedJsonSyntax::validate("true",0,1,1)==J::invalid_limits,"zero bytes budget");
    check(BoundedJsonSyntax::validate("true",4,1,0)==J::invalid_limits,"zero tokens budget");
    for(unsigned v=0;v<256;++v){
        char const s[]{'"',static_cast<char>(static_cast<unsigned char>(v)),'"'};
        bool const valid=v>=32&&v<128&&v!=34&&v!=92;
        check((parse(std::string_view(s,3))==J::valid)==valid,"single byte string classification");
    }
}
void assembled(Lane lane){
    using R=Result;
    BoundedSessionPayload<8> m(lane);
    Token t{lane,1,1,1};
    constexpr std::array<std::uint8_t,4> a{'{','"','x','"'};
    constexpr std::array<std::uint8_t,4> b{':','1','}',' '};
    check(m.link(1,true,0)==R::accepted&&m.begin(1,1,10,0)==R::accepted,"session");
    check(m.start(t,8,5,0)==R::accepted,"start");
    check(m.fragment(t,0,a,false,0)==R::accepted&&!m.take(t,0),"partial not available");
    check(m.fragment(t,4,b,true,1)==R::complete,"assembled");
    auto p=m.take(t,1);
    check(p&&p->size==8&&BoundedJsonSyntax::validate_bytes(std::span(p->bytes).first(p->size),8,1,3)==J::valid,"assembled syntax");
    check(!m.take(t,1)&&m.notify(t,true,1)==R::notified,"single copy retired");
    ++t.operation;
    constexpr std::array<std::uint8_t,3> broken{'[','1',','};
    check(m.start(t,3,5,1)==R::accepted&&m.fragment(t,0,broken,true,1)==R::complete,"structurally complete malformed");
    p=m.take(t,1);
    check(p&&p->size==3&&BoundedJsonSyntax::validate_bytes(std::span(p->bytes).first(p->size),8,2,8)==J::malformed,"syntax rejected after assembly");
    check(m.notify(t,false,1)==R::notification_failed&&!m.take(t,1),"failure no reuse");
}
}
int main(){
    examples();assembled(Lane::http);assembled(Lane::mqtt);assembled(Lane::websocket);
    std::printf("THERMION_OFFLINE_JSON_SYNTAX %u/%u\n",n-failed,n);
    return failed?1:0;
}
