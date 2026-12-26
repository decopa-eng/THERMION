#include "offline/printer_advisory_schema.hpp"
#include <cstdio>
#include <string>
using namespace thm::offline;
namespace {
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr PrinterSession expected{{PrinterProvider::bambu,11,22},1,1};
constexpr std::string_view good=R"({"provider":"bambu","model":11,"firmware":22,"link":1,"session":1,"sequence":1,"activity":{"at":0,"value":"printing"},"progress_permille":{"at":0,"value":0},"chamber_milli_c":{"at":0,"value":-2147483648}})";
static_assert(PrinterAdvisorySchema::decode(good,expected).has_value());
static_assert(PrinterAdvisorySchema::decode(good,expected)->chamber_milli_c->value==std::numeric_limits<std::int32_t>::min());
static_assert(!PrinterAdvisorySchema::decode("{}",expected));
std::string message(std::string_view body,std::string_view seq="1"){
    return std::string(R"({"provider":"bambu","model":11,"firmware":22,"link":1,"session":1,"sequence":)")+
        std::string(seq)+","+std::string(body)+"}";
}
void malformed(){
    constexpr std::string_view bad[]={
        R"("activity":{"at":0,"value":"unknown"})",
        R"("activity":{"at":0,"value":1})",
        R"("activity":{"value":null})",R"("activity":{"at":0})",
        R"("activity":{"at":0,"value":null,"value":"idle"})",
        R"("activity":{"at":0,"\u0061t":1,"value":"idle"})",
        R"("activity":{"at":0,"value":null,"extra":0})",
        R"("activity":{"at":-1,"value":"idle"})",
        R"("activity":{"at":1.0,"value":"idle"})",
        R"("activity":{"at":1e0,"value":"idle"})",
        R"("activity":{"at":18446744073709551616,"value":"idle"})",
        R"("activity":{"at":0,"value":"idle"},"activity":{"at":0,"value":null})",
        R"("activity":{"at":0,"value":"idle"},"\u0061ctivity":{"at":0,"value":null})",
        R"("progress_permille":{"at":0,"value":1001})",
        R"("progress_permille":{"at":0,"value":-0})",
        R"("progress_permille":{"at":0,"value":0.5})",
        R"("progress_permille":{"at":0,"value":true})",
        R"("chamber_milli_c":{"at":0,"value":2147483648})",
        R"("chamber_milli_c":{"at":0,"value":-2147483649})",
        R"("chamber_milli_c":{"at":0,"value":18446744073709551616})",
        R"("chamber_milli_c":{"at":0,"value":"0"})",
        R"("chamber_milli_c":{"at":0,"value":[0]})",
        R"("activity":{"at":0,"value":"idle"},"model":11)",
        R"("activity":{"at":0,"value":"idle"},"\u006dodel":11)",
        R"("activity":{"at":0,"value":"idle"},"heat":true)",
        R"("activity":{"at":0,"value":"idle"},"activity\u0000":null)",
        R"("activity":{"at":0,"value":"idle"},"abcdefghijklmnopqrstuvwxy":0)",
        R"("activity":{"at":0,"value":"idle"},"é":0)"
    };
    for(auto x:bad)check(!PrinterAdvisorySchema::decode(message(x),expected),"closed schema rejection");
    for(auto seq:{"0","-1","1.0","1e0","18446744073709551616","null","true","\"1\""})
        check(!PrinterAdvisorySchema::decode(message(R"("activity":{"at":0,"value":null})",seq),expected),"invalid sequence");
    check(!PrinterAdvisorySchema::decode(R"({"provider":"bambu","model":11,"firmware":22,"link":1,"session":1,"sequence":1})",expected),"no observation");
    check(!PrinterAdvisorySchema::decode(R"({"model":11,"firmware":22,"link":1,"session":1,"sequence":1,"activity":{"at":0,"value":null}})",expected),"missing provider");
    check(!PrinterAdvisorySchema::decode(std::string(good)+std::string(1024,' '),expected),"byte bound");
    check(!PrinterAdvisorySchema::decode(std::string(good)+"{}",expected),"trailing data");
}
void model(){
    auto p=PrinterAdvisorySchema::decode(good,expected);
    check(p&&p->activity&&p->activity->value==PrinterActivity::printing&&p->progress_permille&&p->progress_permille->value==0,"typed decode");
    auto q=PrinterAdvisorySchema::decode(message(R"("\u0061ctivity":{"value":"\u0069dle","\u0061t":0},"chamber_milli_c":{"at":0,"value":2147483647})"),expected);
    check(q&&q->activity&&q->activity->value==PrinterActivity::idle&&q->chamber_milli_c&&q->chamber_milli_c->value==2147483647,"decoded ASCII identity and signed upper bound");
    auto max=PrinterAdvisorySchema::decode(message(R"("progress_permille":{"at":18446744073709551615,"value":1000})","18446744073709551615"),expected);
    check(max&&max->sequence==std::numeric_limits<std::uint64_t>::max()&&max->progress_permille&&max->progress_permille->observed_at==max->sequence,"unsigned upper bound");
    for(unsigned i=0;i<5;++i){
        auto other=expected;
        switch(i){case 0:other.source.provider=PrinterProvider::prusa;break;case 1:++other.source.model;break;
        case 2:++other.source.firmware;break;case 3:++other.link;break;default:++other.session;break;}
        check(!PrinterAdvisorySchema::decode(good,other),"wrong external identity");
    }
    PrinterAdvisoryModel m({expected.source,true,true,true,5,-10000,100000});
    using R=AdvisoryResult;
    check(m.begin(expected,0)==R::accepted,"begin");
    check(p&&m.update(*p,0)==R::refused&&!m.view(0).activity,"fixture range separate from integer type");
    p=PrinterAdvisorySchema::decode(message(R"("activity":{"at":0,"value":"printing"},"progress_permille":{"at":0,"value":0})"),expected);
    check(p&&m.update(*p,0)==R::accepted,"typed update");
    q=PrinterAdvisorySchema::decode(message(R"("progress_permille":{"at":2,"value":null})","2"),expected);
    check(q&&!q->activity&&q->progress_permille&&!q->progress_permille->value&&m.update(*q,2)==R::accepted,"omitted versus unknown");
    auto v=m.view(5);
    check(v.activity&&v.activity->observed_at==0&&v.progress_permille&&v.progress_permille->observed_at==2,"independent timestamps");
    v=m.view(6);check(!v.activity&&v.progress_permille&&!v.progress_permille->value,"independent expiry");
    check(q&&m.update(*q,6)==R::refused,"replay");
    q=PrinterAdvisorySchema::decode(message(R"("activity":{"at":7,"value":"idle"})","3"),expected);
    check(q&&m.update(*q,6)==R::refused,"future rejected by model");
}
}
int main(){
    malformed();model();
    for(auto name:{"bambu","klipper","snapmaker","prusa"}){
        auto src=expected;
        std::string s=message(R"("activity":{"at":0,"value":"idle"})");
        s.replace(s.find("bambu"),5,name);
        if(std::string_view(name)=="klipper")src.source.provider=PrinterProvider::klipper;
        if(std::string_view(name)=="snapmaker")src.source.provider=PrinterProvider::snapmaker;
        if(std::string_view(name)=="prusa")src.source.provider=PrinterProvider::prusa;
        check(PrinterAdvisorySchema::decode(s,src).has_value(),"synthetic provider label");
    }
    std::printf("THERMION_OFFLINE_PRINTER_SCHEMA %u/%u\n",n-failed,n);
    return failed?1:0;
}
