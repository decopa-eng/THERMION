#pragma once
#include "board_sensor_evidence.hpp"
#include "thm/mock_sensor_health.hpp"
namespace thm::qualification::board_sensor_checks {
template<class Check> void run(Check check) {
    using D=EvidenceDisposition;
    constexpr MockSensorConfig cfg{11,22,{1,2,3},5,1};
    MockBoard board;
    MockSensor sensor(cfg);
    auto cap=capture_mock_sensor_health(sensor,0);
    auto p=[&](MockSensorHealthCapture const& c,std::optional<Tick> now=2){
        return inspect_mock_board_sensor(board,c,cfg,now);
    };
    auto absent=p(cap,0);
    check(!absent.sensor&&!absent.board.qualified_revision&&!absent.board.resources_admitted,
        "unqualified board and missing sensor");
    auto submit=[&](SensorRole role,std::uint32_t id,Tick time){
        return sensor.submit({role,id,cfg.epoch,1,1,time,Acquisition::valid,0,0},time);
    };
    check(submit(SensorRole::chamber,11,1)==SampleStatus::valid,"chamber");
    check(submit(SensorRole::element,22,1)==SampleStatus::valid,"element");
    cap=capture_mock_sensor_health(sensor,2);
    check(p(cap).sensor.has_value()&&!p(cap).board.resources_admitted,"coherent mock only");
    check(!p(cap,3).sensor,"stale copied capture");
    check(!p(cap,std::nullopt).sensor,"unknown clock");
    auto bad=cap;bad.raw.channels[0].raw->channel_id=33;bad.control.channels[0]->channel_id=33;
    check(!p(bad).sensor,"paired but foreign channel");
    bad=cap;bad.raw.channels[1].raw->channel_id=11;bad.control.channels[1]->channel_id=11;
    check(!p(bad).sensor,"duplicate channel");
    bad=cap;bad.raw.channels[0].raw.reset();check(!p(bad).sensor,"missing raw");
    bad=cap;bad.control.channels[0].reset();check(!p(bad).sensor,"missing filtered");
    bad=cap;bad.raw.channels[0].raw->acquisition=Acquisition::open_circuit;
    check(!p(bad).sensor,"invalid acquisition");
    bad=cap;bad.raw.context.evaluated_at=8;bad.control.context.evaluated_at=8;
    check(!p(bad,8).sensor,"age cannot be renewed by evaluation");
    bad=cap;bad.raw.channels[0].raw->observed_at=0;bad.control.channels[0]->observed_at=0;
    bad.raw.channels[1].raw->observed_at=2;bad.control.channels[1]->observed_at=2;
    check(!p(bad).sensor,"skew beyond configured mock limit");
    auto stale=capture_mock_sensor_health(sensor,7);check(!p(stale,7).sensor,"owner expired pair");
    check(sensor.restart({1,2,4},8)==RestartStatus::restarted,"restart");
    check(!p(capture_mock_sensor_health(sensor,8),8).sensor,"new epoch not old identity");
    constexpr BoardSensorIdentity identity{1,2,3,{11,22},cfg.epoch};
    constexpr EvidenceDigest a{1},b{2},c{3},d{4};
    BoardSensorEvidence record{identity,d,{{{11,a,b,c},{22,a,b,c}}},1};
    auto verify=[&](std::optional<BoardSensorEvidence> const& r,
                    std::optional<Tick> now=2){return inspect_board_sensor_record(identity,r,now,5);};
    check(verify(record)==D::metadata_consistent_only,"complete references are metadata only");
    check(verify({})==D::unavailable,"missing record");
    check(verify(record,std::nullopt)==D::unavailable,"missing clock");
    check(verify(record,0)==D::inconsistent,"future record");
    check(verify(record,6)==D::metadata_consistent_only,"inclusive age boundary");
    check(verify(record,7)==D::stale,"expired evidence");
    auto r=record;r.identity.board=0;check(verify(r)==D::inconsistent,"unknown board");
    r=record;r.identity.variant=9;check(verify(r)==D::inconsistent,"wrong variant");
    r=record;r.identity.hardware_revision=9;check(verify(r)==D::inconsistent,"wrong hardware revision");
    r=record;r.identity.epoch.calibration=9;check(verify(r)==D::inconsistent,"old calibration generation");
    r=record;r.board_variant_record={};check(verify(r)==D::unavailable,"missing board record");
    r=record;r.calibration[0].channel=22;check(verify(r)==D::inconsistent,"wrong calibration channel");
    r=record;r.calibration[0].calibration_scope={};check(verify(r)==D::unavailable,"missing calibration scope");
    r=record;r.calibration[0].uncertainty_report={};check(verify(r)==D::unavailable,"missing uncertainty");
    r=record;r.calibration[1].independent_source={};check(verify(r)==D::unavailable,"missing independent source");
    r=record;r.calibration[1].independent_source=b;check(verify(r)==D::inconsistent,"duplicated evidence role");
    check(inspect_board_sensor_record({},record,2,5)==D::unavailable,"unknown expected board");
}
}
