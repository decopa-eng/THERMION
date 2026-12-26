#include "thm/mock_validated_config.hpp"
#include "thm/mock_validated_safety_config.hpp"
#include "thm/mock_validated_mode_config.hpp"
#include "thm/mock_sensor.hpp"
#include <cstdio>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr MockSensorConfig cfg{11,22,{1,2,3},5,1};
constexpr MockSafetyConfig scfg{cfg,7,100,100};
struct Storage {
    std::optional<MockConfigRecord> value{MockConfigRecord{mock_config_schema,7,{true,1}}};
    ConfigCommit outcome{ConfigCommit::committed};
    unsigned reads{},writes{};
    static ConfigRead read(void* p) noexcept {
        auto& s=*static_cast<Storage*>(p);++s.reads;
        return {s.value?ConfigReadStatus::record:ConfigReadStatus::unavailable,s.value};
    }
    static ConfigCommit commit(void* p,MockConfigRecord const& prior,MockConfigRecord const& next) noexcept {
        auto& s=*static_cast<Storage*>(p);++s.writes;
        if(s.value!=prior)return ConfigCommit::not_committed;
        if(s.outcome==ConfigCommit::committed)s.value=next;
        return s.outcome;
    }
    ConfigStoragePort port() noexcept{return {this,read,commit};}
};
struct Fixture {
    std::optional<MockConfigRecord> value{};
    mutable unsigned reads{};
    static std::optional<MockConfigRecord> read(void const* p) noexcept {
        auto const& s=*static_cast<Fixture const*>(p);++s.reads;return s.value;
    }
    MockValidatedConfigPort port() const& noexcept{return {this,read};}
};
template<class T> concept HasPort=requires(T&& v){validated_config_port(static_cast<T&&>(v));};
}
static_assert(HasPort<MockConfig&>);
static_assert(HasPort<MockConfig const&>);
static_assert(!HasPort<MockConfig>);
static_assert(!HasPort<MockConfig const>);
int main(){
    Storage store;MockConfig config(store.port());auto port=validated_config_port(config);
    MockSafety safety(scfg);MockModes modes(7);MockSensor sensor(cfg);
    check(sensor.submit({SensorRole::chamber,11,cfg.epoch,1,1,0,Acquisition::valid,20,1},0)==SampleStatus::valid,"chamber");
    check(sensor.submit({SensorRole::element,22,cfg.epoch,1,1,0,Acquisition::valid,20,1},0)==SampleStatus::valid,"element");
    MockSafetyInput input{};input.now=0;input.raw=sensor.snapshot(0);input.config_generation=7;
    input.authority_generation=1;input.stop_asserted=true;
    input.deadline=input.cooling=input.protection=input.consistency=input.fault_restore=input.maintenance_clear=MockEvidence::satisfied;
    auto evaluate=[&](){return evaluate_with_validated_config(safety,input,port);};
    auto d=evaluate();check(d.current==fault_bit(MockFault::config)&&d.inhibited(),"unloaded config latches");
    auto v=observe_with_validated_config(modes,{0,7,true,true},port);
    check(!v.ready&&v.stop_asserted(),"unloaded config not ready");
    check(config.reload().status==ConfigStatus::loaded,"confirmed load");
    auto n=store.reads;auto w=store.writes;
    auto copy=port.current();check(copy&&copy->generation==7,"confirmed view");
    if(copy)copy->generation=99;
    auto const unchanged=port.current();
    check(unchanged&&unchanged->generation==7&&store.reads==n&&store.writes==w,"copy no storage access");
    d=evaluate();check(d.current==0&&d.latched==fault_bit(MockFault::config),"recovery retains latch");
    v=observe_with_validated_config(modes,{0,7,true,false},port);
    check(!v.ready&&v.stop_asserted(),"matching config not safety clearance");
    check(safety.acknowledge(input,d.incident)==MockAcknowledge::cleared_without_rearm,"explicit fixture acknowledgement");
    d=evaluate();check(d.current==0&&d.latched==0&&d.inhibited(),"mock latch cleared not permit");
    v=observe_with_validated_config(modes,{0,7,true,true},port);
    check(v.ready&&v.stop_asserted(),"separate readiness still STOP");
    auto old=v.generation;
    check(modes.submit({MockIntent::user_fan,MockSource::local,old,1,5},{0,7,true,true})==ModeResult::admitted_mock,"synthetic intent");
    old=modes.view().generation;
    check(config.update({7,{true,2},true}).status==ConfigStatus::committed,"confirmed change");
    d=evaluate();check(d.current==fault_bit(MockFault::config)&&d.latched!=0,"stale consumer context rejected");
    v=observe_with_validated_config(modes,{0,7,true,true},port);
    check(!v.ready&&v.stop_asserted()&&v.generation!=old,"change revokes mode");
    input.config_generation=8;
    d=evaluate();check(d.current==fault_bit(MockFault::config),"existing safety owner rejects new generation");
    v=observe_with_validated_config(modes,{0,8,true,true},port);
    check(!v.ready&&v.stop_asserted(),"existing mode owner rejects new generation");
    store.outcome=ConfigCommit::unknown;
    check(config.update({8,{true,3},true}).status==ConfigStatus::uncertain,"uncertain commit");
    check(!port.current()&&matched_mock_config_generation(port,8)==0,"uncertain not current");
    check(config.reload().status==ConfigStatus::loaded,"explicit reload");
    check(matched_mock_config_generation(port,8)==8&&matched_mock_config_generation(port,7)==0,"reload no stale generation rewrite");
    store.value=MockConfigRecord{mock_config_schema,8,{true,3}};
    check(config.reload().status==ConfigStatus::invalid_record&&!port.current(),"same generation conflicting record invalidates view");
    store.value=MockConfigRecord{mock_config_schema,7,{true,1}};
    check(config.reload().status==ConfigStatus::invalid_record&&!port.current(),"rollback invalidates view");
    Fixture f;check(matched_mock_config_generation(f.port(),7)==0&&f.reads==1,"one read missing");
    f.value=MockConfigRecord{0,7,{true,1}};
    check(matched_mock_config_generation(f.port(),7)==0,"invalid schema");
    f.value=MockConfigRecord{mock_config_schema,0,{true,1}};
    check(matched_mock_config_generation(f.port(),0)==0,"zero generation");
    f.value=MockConfigRecord{mock_config_schema,7,{true,4}};
    check(matched_mock_config_generation(f.port(),7)==0,"invalid preference");
    f.value=MockConfigRecord{mock_config_schema,7,{false,1}};
    check(matched_mock_config_generation(f.port(),7)==0,"disabled inconsistent preference");
    f.value=MockConfigRecord{mock_config_schema,7,{true,1}};
    check(matched_mock_config_generation(f.port(),7)==7,"valid record");
    f.value.reset();check(matched_mock_config_generation(f.port(),7)==0,"no fallback");
    check(matched_mock_config_generation({},7)==0,"absent port");
    check(matched_mock_config_generation({nullptr,Fixture::read},7)==0,"absent context");
    check(matched_mock_config_generation({&f,nullptr},7)==0,"absent function");
    input.config_generation=7;input.deadline=MockEvidence::unknown;
    d=evaluate();check((d.current&fault_bit(MockFault::config))&&(d.current&fault_bit(MockFault::deadline)),"other safety fault preserved");
    std::printf("THERMION_VALIDATED_CONFIG_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
