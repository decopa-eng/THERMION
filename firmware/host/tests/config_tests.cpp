#include "thm/mock_config.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label) {++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
using S=ConfigStatus;
constexpr MockConfigRecord initial{mock_config_schema,1,{true,1}};
constexpr MockConfigRecord updated{mock_config_schema,2,{true,2}};
enum class Injection { normal, before, after_unknown, before_unknown, corrupt, false_success, read_loss };
struct Store {
    ConfigRead data{ConfigReadStatus::record,initial};
    Injection inject{};
    unsigned writes{};
    static ConfigRead read(void* p) noexcept {return static_cast<Store*>(p)->data;}
    static ConfigCommit commit(void* p,MockConfigRecord const& before,MockConfigRecord const& next) noexcept {
        auto& s=*static_cast<Store*>(p);
        ++s.writes;
        if(s.data.status!=ConfigReadStatus::record || s.data.value!=before) return ConfigCommit::not_committed;
        switch(s.inject) {
        case Injection::before:return ConfigCommit::not_committed;
        case Injection::before_unknown:return ConfigCommit::unknown;
        case Injection::false_success:return ConfigCommit::committed;
        case Injection::corrupt:s.data={ConfigReadStatus::corrupt,{}};return ConfigCommit::unknown;
        case Injection::read_loss:s.data={ConfigReadStatus::unavailable,{}};return ConfigCommit::committed;
        default:s.data={ConfigReadStatus::record,next};
            return s.inject==Injection::after_unknown?ConfigCommit::unknown:ConfigCommit::committed;
        }
    }
    ConfigStoragePort port() & noexcept {return {this,read,commit};}
};
void expect(ConfigOutcome const& r,S status,bool accepted,bool write,
            std::optional<MockConfigRecord> confirmed,char const* label) {
    check(r.status==status&&r.accepted==accepted&&r.persistence_requested==write&&r.confirmed==confirmed,label);
}
}
static_assert(!std::is_copy_constructible_v<MockConfig>);
int main(){
    Store s;MockConfig c(s.port());
    expect(c.update({1,{true,2},true}),S::unavailable,false,false,{},"no update before load");
    expect(c.reload(),S::loaded,false,false,initial,"explicit load");
    auto copied=c.view();copied->preferences.detail_level=3;
    check(c.view()==initial,"copy cannot mutate owner");
    expect(c.update({1,{true,2},false}),S::unauthorized,false,false,initial,"authorization required");
    expect(c.update({2,{true,2},true}),S::stale_generation,false,false,initial,"expected generation");
    expect(c.update({1,{false,1},true}),S::invalid_preferences,false,false,initial,"cross field invalid");
    expect(c.update({1,{true,4},true}),S::invalid_preferences,false,false,initial,"range invalid");
    expect(c.update({1,initial.preferences,true}),S::unchanged,true,false,initial,"unchanged no write");
    check(s.writes==0,"invalid and no-op requests do not write");
    expect(c.update({1,updated.preferences,true}),S::committed,true,true,updated,"commit confirmed");
    check(s.writes==1&&s.data.value==updated,"complete record transaction");
    expect(c.update({1,{false,0},true}),S::stale_generation,false,false,updated,"retired generation");
    MockConfig reboot(s.port());
    expect(reboot.reload(),S::loaded,false,false,updated,"restore committed preference only");
    s.data.value=initial;
    expect(c.reload(),S::invalid_record,false,false,{},"rollback rejected in same instance");
    s.data.value=updated;
    expect(c.reload(),S::loaded,false,false,updated,"known generation restored");
    s.data.value->preferences={false,0};
    expect(c.reload(),S::invalid_record,false,false,{},"same-generation mutation rejected");
    for(auto inject:{Injection::before,Injection::after_unknown,Injection::before_unknown,
                    Injection::corrupt,Injection::false_success,Injection::read_loss}) {
        Store f;f.inject=inject;MockConfig obj(f.port());
        expect(obj.reload(),S::loaded,false,false,initial,"interruption setup");
        auto result=obj.update({1,updated.preferences,true});
        if(inject==Injection::before)
            expect(result,S::not_committed,true,true,initial,"definite no commit");
        else
            expect(result,S::uncertain,true,true,{},"uncertain result hides current");
        check(f.writes==1,"no auto retry");
        if(inject==Injection::after_unknown)
            expect(obj.reload(),S::loaded,false,false,updated,"explicit reload after commit");
        else if(inject==Injection::corrupt)
            expect(obj.reload(),S::invalid_record,false,false,{},"corrupt record not erased");
        else if(inject==Injection::read_loss)
            expect(obj.reload(),S::unavailable,false,false,{},"unavailable not defaulted");
        else
            expect(obj.reload(),S::loaded,false,false,initial,"explicit prior reload");
        check(f.writes==1,"reload no writes");
    }
    Store competing;MockConfig stale(competing.port());
    expect(stale.reload(),S::loaded,false,false,initial,"CAS baseline");
    competing.data.value=updated;
    expect(stale.update({1,{false,0},true}),S::uncertain,true,true,{},"CAS mismatch not overwritten");
    check(competing.data.value==updated,"competing record intact");
    expect(stale.reload(),S::loaded,false,false,updated,"explicit competing record load");
    for(unsigned k=0;k<7;++k) {
        Store bad;
        if(k==0)bad.data={ConfigReadStatus::absent,{}};
        if(k==1)bad.data={ConfigReadStatus::record,{}};
        if(k==2)bad.data.value->schema=2;
        if(k==3)bad.data.value->generation=0;
        if(k==4)bad.data.value->preferences={false,3};
        if(k==5)bad.data={ConfigReadStatus::corrupt,initial};
        if(k==6)bad.data={ConfigReadStatus::unavailable,initial};
        MockConfig obj(bad.port());
        expect(obj.reload(),k==0?S::unavailable:S::invalid_record,false,false,{},"invalid restore");
        check(bad.writes==0,"no destructive recovery");
    }
    MockConfig missing({});
    expect(missing.reload(),S::unavailable,false,false,{},"missing port");
    Store maximum;maximum.data.value->generation=std::numeric_limits<std::uint64_t>::max();
    MockConfig max(maximum.port());(void)max.reload();
    expect(max.update({maximum.data.value->generation,{true,2},true}),S::exhausted,false,false,maximum.data.value,"no generation wrap");
    check(maximum.writes==0,"exhaustion no writes");
    Store stale_noop;MockConfig noop(stale_noop.port());
    expect(noop.reload(),S::loaded,false,false,initial,"stale no-op setup");
    stale_noop.data.value=updated;
    expect(noop.update({1,initial.preferences,true}),S::uncertain,false,false,{},"no-op must not confirm stale record");
    check(stale_noop.writes==0,"stale no-op no write");
    expect(noop.reload(),S::loaded,false,false,updated,"no-op explicit recovery");
    stale_noop.data={ConfigReadStatus::unavailable,{}};
    expect(noop.update({2,updated.preferences,true}),S::uncertain,false,false,{},"no-op read loss unknown");
    check(stale_noop.writes==0,"unavailable no-op no write");
    // Independently vary commit disposition and readback status/value.
    // Verify exact callback count, ordering, full-record CAS and hidden
    // current state during both commit and fresh readback.
    struct MatrixStore {
        ConfigRead data{ConfigReadStatus::record,initial};
        ConfigRead after{};
        ConfigCommit disposition{};
        MockConfig* owner{};
        unsigned reads{},writes{};
        bool valid{true};
        static ConfigRead read(void* p) noexcept {
            auto& m=*static_cast<MatrixStore*>(p);
            ++m.reads;
            if(m.writes!=0)
                m.valid=m.valid&&m.reads==2&&m.owner&&!m.owner->view();
            return m.data;
        }
        static ConfigCommit commit(void* p,MockConfigRecord const& before,
                                   MockConfigRecord const& next) noexcept {
            auto& m=*static_cast<MatrixStore*>(p);
            ++m.writes;
            m.valid=m.valid&&m.reads==1&&m.writes==1&&m.owner&&
                !m.owner->view()&&before==initial&&next==updated;
            m.data=m.after;
            return m.disposition;
        }
        ConfigStoragePort port() noexcept {return {this,read,commit};}
    };
    for(auto disposition:{ConfigCommit::not_committed,ConfigCommit::committed,
                          ConfigCommit::unknown,static_cast<ConfigCommit>(255)}){
        for(auto status:{ConfigReadStatus::unavailable,ConfigReadStatus::absent,
                         ConfigReadStatus::corrupt,ConfigReadStatus::record,
                         static_cast<ConfigReadStatus>(255)}){
            for(unsigned variant=0;variant<6;++variant){
                MatrixStore m;
                m.disposition=disposition;m.after.status=status;
                if(variant==1)m.after.value=initial;
                if(variant>=2)m.after.value=updated;
                if(variant==3)m.after.value->schema=9;
                if(variant==4)m.after.value->generation=3;
                if(variant==5)m.after.value->preferences={false,0};
                MockConfig obj(m.port());m.owner=&obj;
                expect(obj.reload(),S::loaded,false,false,initial,"matrix loaded");
                auto const result=obj.update({1,updated.preferences,true});
                bool const committed=disposition==ConfigCommit::committed&&
                    status==ConfigReadStatus::record&&variant==2;
                bool const unchanged=disposition==ConfigCommit::not_committed&&
                    status==ConfigReadStatus::record&&variant==1;
                auto const expected=committed?std::optional<MockConfigRecord>{updated}:
                    unchanged?std::optional<MockConfigRecord>{initial}:std::nullopt;
                expect(result,committed?S::committed:unchanged?S::not_committed:S::uncertain,
                       true,true,expected,"matrix exact transaction outcome");
                check(obj.view()==expected,"matrix exact public view");
                check(m.valid&&m.writes==1&&m.reads==2,"matrix one commit then one read");
            }
        }
    }
    std::printf("THERMION_CONFIG_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
