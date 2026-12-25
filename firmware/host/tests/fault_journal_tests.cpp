#include "thm/mock_fault_journal.hpp"
#include "thm/mock_safety.hpp"
#include "thm/mock_sensor.hpp"
#include <cstdio>
#include <limits>
#include <type_traits>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
using S=FaultJournalStatus;
constexpr std::uint64_t domain=42;
constexpr auto open=fault_bit(MockFault::sensor_open);
constexpr auto shorted=fault_bit(MockFault::sensor_short);
constexpr auto restore=fault_bit(MockFault::restore);
constexpr FaultRecord clean{fault_record_schema,domain,1,0};
constexpr FaultRecord first{fault_record_schema,domain,2,open};
constexpr FaultRecord both{fault_record_schema,domain,3,open|shorted};
enum class Cut {normal,before,unknown_before,unknown_after,corrupt,read_loss,false_success};
struct Store {
    FaultRead data{ConfigReadStatus::record,clean};
    Cut cut{};
    unsigned writes{};
    static FaultRead read(void* p) noexcept {return static_cast<Store*>(p)->data;}
    static ConfigCommit commit(void* p,FaultRecord const& prior,FaultRecord const& next) noexcept {
        auto& s=*static_cast<Store*>(p);++s.writes;
        if(s.data.status!=ConfigReadStatus::record||s.data.value!=prior) return ConfigCommit::not_committed;
        switch(s.cut) {
        case Cut::before:return ConfigCommit::not_committed;
        case Cut::unknown_before:return ConfigCommit::unknown;
        case Cut::unknown_after:s.data.value=next;return ConfigCommit::unknown;
        case Cut::corrupt:s.data={ConfigReadStatus::corrupt,{}};return ConfigCommit::unknown;
        case Cut::read_loss:s.data={ConfigReadStatus::unavailable,{}};return ConfigCommit::committed;
        case Cut::false_success:return ConfigCommit::committed;
        default:s.data.value=next;return ConfigCommit::committed;
        }
    }
    FaultStoragePort port() & noexcept {return {this,read,commit};}
};
void expect(FaultJournalOutcome r,S s,bool write,std::optional<FaultRecord> confirmed,MockFaultMask pending,char const* label) {
    check(r.status==s&&r.persistence_requested==write&&r.confirmed==confirmed&&r.pending==pending,label);
}
constexpr MockSensorConfig sc{11,22,{1,2,3},10,2};
constexpr MockSafetyConfig cfg{sc,7,100,200};
constexpr auto good=MockEvidence::satisfied;
MockSafetyInput healthy(Tick t=0) {
    MockSensor sensor(sc);
    auto a=MockObservation{SensorRole::chamber,11,sc.epoch,1,1,t,Acquisition::valid,17,2};
    auto b=MockObservation{SensorRole::element,22,sc.epoch,1,1,t,Acquisition::valid,17,2};
    check(sensor.submit(a,t)==SampleStatus::valid&&sensor.submit(b,t)==SampleStatus::valid,"fixture pair");
    return {t,sensor.snapshot(t),7,1,true,good,good,good,good,good,good};
}
}
static_assert(!std::is_copy_constructible_v<MockFaultJournal>);
int main(){
    Store store;MockFaultJournal journal(store.port(),domain);
    expect(journal.record(open),S::unavailable,false,{},open,"record before restore retained pending");
    expect(journal.reload(),S::loaded,false,clean,open,"load cannot erase pending");
    check(journal.restore_for_boot().unresolved,"pending restore unavailable");
    expect(journal.record(0),S::committed,true,first,0,"explicit pending flush");
    expect(journal.record(open),S::unchanged,false,first,0,"duplicate no write");
    expect(journal.record(shorted),S::committed,true,both,0,"fault union");
    expect(journal.record(0),S::unchanged,false,both,0,"zero cannot clear");
    check(store.writes==2,"only changed union writes");
    MockFaultJournal reboot(store.port(),domain);
    expect(reboot.reload(),S::loaded,false,both,0,"new owner restores record");
    MockSafety safety(cfg,domain,reboot.restore_for_boot());
    auto input=healthy();
    auto d=safety.evaluate(input);
    check(d.current==0&&d.latched==(open|shorted)&&d.inhibited()&&d.stop_asserted,"restored reasons block despite healthy raw");
    check(safety.acknowledge(input,d.incident)==MockAcknowledge::refused,"no durable clear path");
    check(safety.evaluate(input).latched==(open|shorted),"restored reasons retained");
    store.data.value=first;
    expect(journal.reload(),S::invalid_record,false,{},0,"rollback rejected");
    auto deletion=both;++deletion.revision;deletion.reasons=open;
    store.data.value=deletion;
    expect(journal.reload(),S::invalid_record,false,{},0,"new revision cannot delete reasons");
    store.data.value=both;
    expect(journal.reload(),S::loaded,false,both,0,"known record returns");
    for(auto cut:{Cut::before,Cut::unknown_before,Cut::unknown_after,Cut::corrupt,Cut::read_loss,Cut::false_success}) {
        Store f;f.cut=cut;MockFaultJournal j(f.port(),domain);
        expect(j.reload(),S::loaded,false,clean,0,"cut setup");
        auto const outcome=j.record(open);
        if(cut==Cut::before) expect(outcome,S::not_committed,true,clean,open,"definite no commit");
        else expect(outcome,S::uncertain,true,{},open,"unknown commit");
        check(outcome.pending==open&&f.writes==1,"pending and no auto retry");
        MockSafety blocked(cfg,domain,j.restore_for_boot());
        auto in=healthy();
        auto d2=blocked.evaluate(in);
        check((d2.latched&open)!=0&&d2.inhibited()&&
            ((cut==Cut::unknown_after)?d2.current==0:(d2.current&restore)!=0),
            "fresh boot read preserves fault or explicit uncertainty");
        if(cut==Cut::unknown_after)
            expect(j.reload(),S::loaded,false,first,0,"readback reconciles complete record");
        else if(cut==Cut::corrupt)
            expect(j.reload(),S::invalid_record,false,{},open,"corruption retained");
        else if(cut==Cut::read_loss)
            expect(j.reload(),S::unavailable,false,{},open,"read loss retained");
        else {
            expect(j.reload(),S::loaded,false,clean,open,"prior record with pending fault");
            f.cut=Cut::normal;
            expect(j.record(0),S::committed,true,first,0,"explicit retry preserves reason");
        }
    }
    for(unsigned k=0;k<7;++k) {
        Store f;
        if(k==0)f.data={ConfigReadStatus::absent,{}};
        if(k==1)f.data={ConfigReadStatus::record,{}};
        if(k==2)f.data.value->schema=9;
        if(k==3)f.data.value->domain=9;
        if(k==4)f.data.value->revision=0;
        if(k==5)f.data.value->reasons=1U<<31;
        if(k==6)f.data={ConfigReadStatus::corrupt,clean};
        MockFaultJournal j(f.port(),domain);
        expect(j.reload(),k==0?S::unavailable:S::invalid_record,false,{},0,"invalid restore");
        MockSafety blocked(cfg,domain,j.restore_for_boot());
        auto in=healthy();auto d2=blocked.evaluate(in);
        check((d2.current&restore)!=0&&blocked.acknowledge(in,d2.incident)==MockAcknowledge::refused,
            "invalid boot restore remains blocked");
        check(f.writes==0,"no destructive restore");
    }
    Store max;max.data.value->revision=std::numeric_limits<std::uint64_t>::max();
    MockFaultJournal exhausted(max.port(),domain);(void)exhausted.reload();
    expect(exhausted.record(open),S::exhausted,false,max.data.value,open,"no revision wrap");
    expect(exhausted.record(1U<<31),S::invalid_reasons,false,max.data.value,open,"unknown reason rejected");
    Store live;MockFaultJournal live_journal(live.port(),domain);(void)live_journal.reload();
    MockSafety live_safety(cfg,domain,live_journal.restore_for_boot());
    auto in=healthy();
    check(live_safety.evaluate(in).current==0,"clean fixture boot");
    in.raw.channels[0].status=SampleStatus::open_circuit;
    auto live_fault=live_safety.evaluate(in);
    check((live_fault.latched&open)!=0&&live_fault.inhibited(),"fault immediate before storage");
    live.cut=Cut::before;
    auto failed=live_journal.record(live_fault.latched);
    check(failed.status==S::not_committed&&failed.pending==live_fault.latched,"write failure recorded separately");
    check(live_safety.evaluate(healthy(1)).latched==live_fault.latched,"write failure cannot clear safety");
    // Confirmed historical reasons must survive a failed fresh boot read.
    Store stale;stale.data.value=both;MockFaultJournal old(stale.port(),domain);
    expect(old.reload(),S::loaded,false,both,0,"historical baseline");
    stale.data={ConfigReadStatus::unavailable,{}};
    auto boot=old.restore_for_boot();
    check(!boot.record&&boot.unresolved&&boot.retained_reasons==(open|shorted),"fresh read loss retains historical reasons");
    MockSafety historic(cfg,domain,boot);
    auto h=historic.evaluate(healthy());
    check((h.current&restore)!=0&&(h.latched&(open|shorted))==(open|shorted),"historical latch and restore uncertainty");
    stale.data={ConfigReadStatus::record,first};
    boot=old.restore_for_boot();
    check(!boot.record&&boot.unresolved&&boot.retained_reasons==(open|shorted),"fresh rollback read not accepted");
    check(stale.writes==0,"boot validation never writes");
    Store pending_store;MockFaultJournal pending_journal(pending_store.port(),domain);
    (void)pending_journal.reload();pending_store.cut=Cut::before;
    (void)pending_journal.record(open);
    auto pending_boot=pending_journal.restore_for_boot();
    check(pending_boot.record==clean&&pending_boot.retained_reasons==open&&pending_boot.unresolved,"pending reason survives boot view");
    MockSafety pending_safety(cfg,domain,pending_boot);
    h=pending_safety.evaluate(healthy());
    check((h.latched&open)!=0&&(h.current&restore)!=0,"pending reason plus restore fault");
    FaultRestoreView contradictory{clean,open,false};
    MockSafety inconsistent(cfg,domain,contradictory);
    h=inconsistent.evaluate(healthy());
    check((h.current&restore)!=0&&(h.latched&open)!=0,"contradictory retained mask fail closed");
    FaultRestoreView unknown_bits{clean,1U<<31,false};
    MockSafety unknown(cfg,domain,unknown_bits);
    h=unknown.evaluate(healthy());
    check((h.current&restore)!=0&&(h.latched&~known_fault_mask)==0,"unknown reason never accepted");
    // Independent disposition/readback matrix with a nonempty historical
    // watermark and a new pending fault. Preserve the exact union even
    // after a subsequent fresh boot read fails.
    struct MatrixStore {
        FaultRead data{ConfigReadStatus::record,first};
        FaultRead after{};
        ConfigCommit disposition{};
        unsigned reads{},writes{};
        bool valid{true};
        static FaultRead read(void* p) noexcept {
            auto& m=*static_cast<MatrixStore*>(p);
            ++m.reads;
            return m.data;
        }
        static ConfigCommit commit(void* p,FaultRecord const& prior,
                                   FaultRecord const& next) noexcept {
            auto& m=*static_cast<MatrixStore*>(p);
            ++m.writes;
            m.valid=m.valid&&m.reads==1&&m.writes==1&&prior==first&&next==both;
            m.data=m.after;
            return m.disposition;
        }
        FaultStoragePort port() noexcept {return {this,read,commit};}
    };
    for(auto disposition:{ConfigCommit::not_committed,ConfigCommit::committed,
                          ConfigCommit::unknown,static_cast<ConfigCommit>(255)}){
        for(auto status:{ConfigReadStatus::unavailable,ConfigReadStatus::absent,
                         ConfigReadStatus::corrupt,ConfigReadStatus::record,
                         static_cast<ConfigReadStatus>(255)}){
            for(unsigned variant=0;variant<8;++variant){
                MatrixStore m;
                m.disposition=disposition;m.after.status=status;
                if(variant==1)m.after.value=first;
                if(variant>=2)m.after.value=both;
                if(variant==3)m.after.value->schema=9;
                if(variant==4)m.after.value->domain=9;
                if(variant==5)m.after.value->revision=4;
                if(variant==6)m.after.value->reasons=shorted;
                if(variant==7)m.after.value->reasons|=1U<<31;
                MockFaultJournal obj(m.port(),domain);
                expect(obj.reload(),S::loaded,false,first,0,"matrix loaded");
                auto const result=obj.record(shorted);
                bool const committed=disposition==ConfigCommit::committed&&
                    status==ConfigReadStatus::record&&variant==2;
                bool const unchanged=disposition==ConfigCommit::not_committed&&
                    status==ConfigReadStatus::record&&variant==1;
                auto const confirmed=committed?std::optional<FaultRecord>{both}:
                    unchanged?std::optional<FaultRecord>{first}:std::nullopt;
                expect(result,committed?S::committed:unchanged?S::not_committed:S::uncertain,
                       true,confirmed,committed?0U:shorted,"matrix transaction");
                check(m.valid&&m.writes==1&&m.reads==2,"matrix one commit then one read");
                m.data={ConfigReadStatus::unavailable,{}};
                auto const view=obj.restore_for_boot();
                check(!view.record&&view.unresolved&&view.retained_reasons==(open|shorted),
                      "matrix union survives read loss");
                check(m.writes==1&&m.reads==3,"matrix restore read only");
                // Old confirmed record remains admissible only if the new
                // record was never confirmed. Pending faults cannot vanish.
                m.data={ConfigReadStatus::record,first};
                auto const restored=obj.restore_for_boot();
                check(restored.record==(committed?std::nullopt:std::optional<FaultRecord>{first})&&
                    restored.unresolved&&restored.retained_reasons==(open|shorted),
                    "matrix old record cannot discard union");
                m.data={ConfigReadStatus::record,both};
                auto const final_view=obj.restore_for_boot();
                check(final_view.record==both&&!final_view.unresolved&&
                    final_view.retained_reasons==(open|shorted),"matrix exact reconciliation");
                check(m.writes==1&&m.reads==5,"matrix no automatic retry");
            }
        }
    }
    // A duplicate fault must not claim that a stale cached record is current.
    Store stale_duplicate;stale_duplicate.data.value=both;
    MockFaultJournal duplicate(stale_duplicate.port(),domain);
    expect(duplicate.reload(),S::loaded,false,both,0,"duplicate baseline");
    stale_duplicate.data.value=first;
    expect(duplicate.record(open),S::uncertain,false,{},open,"stale duplicate unconfirmed");
    auto const duplicate_boot=duplicate.restore_for_boot();
    check(!duplicate_boot.record&&duplicate_boot.unresolved&&
        duplicate_boot.retained_reasons==(open|shorted),"duplicate rollback preserves history");
    check(stale_duplicate.writes==0,"duplicate no destructive write");
    std::printf("THERMION_FAULT_JOURNAL_CHECKS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
