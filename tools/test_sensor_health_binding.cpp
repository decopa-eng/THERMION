#include "thm/mock_sensor_health.hpp"
#include "thm/mock_sensor_health_reader.hpp"
#include <cstdio>
using namespace thm;
namespace {
unsigned checks{},failures{};
void check(bool ok,char const* label){++checks;if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",label);}}
constexpr MockSensorConfig config{11,22,{1,2,3},5,1};
MockObservation sample(SensorRole role,std::uint64_t seq,Tick now,Acquisition state=Acquisition::valid){
    return {role,role==SensorRole::chamber?11U:22U,config.epoch,seq,seq,now,state,20,1};
}
void pair(MockSensor& sensor,std::uint64_t seq,Tick now){
    check(sensor.submit(sample(SensorRole::chamber,seq,now),now)==SampleStatus::valid,"chamber submit");
    check(sensor.submit(sample(SensorRole::element,seq,now),now)==SampleStatus::valid,"element submit");
}
}
int main(){
    MockSensor sensor(config);
    auto v=inspect_mock_sensor_health(capture_mock_sensor_health(sensor,0));
    check(v&&v->channels[0].quality==SampleStatus::missing&&!v->channels[0].last_raw,"missing not zero");
    pair(sensor,1,1);
    v=inspect_mock_sensor_health(capture_mock_sensor_health(sensor,2));
    check(v&&v->status==SnapshotStatus::coherent_mock&&v->channels[0].raw_age==1&&v->channels[1].filtered&&
          !v->channels[0].measured_loss&&!v->channels[0].predecessor_age,"coherent identity age no loss");
    pair(sensor,2,3);
    auto valid=capture_mock_sensor_health(sensor,4);
    v=inspect_mock_sensor_health(valid);
    check(v&&v->channels[0].last_raw==v->channels[0].filtered&&v->channels[0].predecessor_sequence==1&&
          v->channels[0].predecessor_age==3,"filtered predecessor provenance");
    auto forged=valid;forged.control.context.evaluated_at=5;
    check(!inspect_mock_sensor_health(forged),"mixed tick rejected");
    forged=valid;forged.control.channels[0]->sequence=9;
    check(!inspect_mock_sensor_health(forged),"mismatched identity rejected");
    forged=valid;forged.control.channels[0]->predecessor_time.reset();
    check(!inspect_mock_sensor_health(forged),"half predecessor rejected");
    forged=valid;forged.control.channels[0]->predecessor_time=3;
    check(!inspect_mock_sensor_health(forged),"nonprior time rejected");
    forged=valid;forged.raw.channels[0].raw->channel_id=0;
    check(!inspect_mock_sensor_health(forged),"zero identity rejected");
    forged=valid;forged.raw.channels[0].status=static_cast<SampleStatus>(255);
    check(!inspect_mock_sensor_health(forged),"unknown quality rejected");
    forged=valid;forged.raw.channels[0].raw->acquisition=Acquisition::short_circuit;
    check(!inspect_mock_sensor_health(forged),"fault masquerading as valid rejected");
    forged=valid;forged.control.channels[0].reset();
    check(!inspect_mock_sensor_health(forged),"missing coherent filtered rejected");
    check(sensor.submit(sample(SensorRole::chamber,2,3),4)==SampleStatus::replay_or_order,"replay");
    v=inspect_mock_sensor_health(capture_mock_sensor_health(sensor,4));
    check(v&&v->channels[0].quality==SampleStatus::replay_or_order&&v->channels[0].last_raw&&
          v->channels[0].raw_age==1&&!v->channels[0].filtered&&!v->channels[1].filtered,"historical raw after rejection");
    check(sensor.submit(sample(SensorRole::chamber,3,5,Acquisition::open_circuit),5)==SampleStatus::open_circuit,"fault sample");
    v=inspect_mock_sensor_health(capture_mock_sensor_health(sensor,5));
    check(v&&v->channels[0].quality==SampleStatus::open_circuit&&v->channels[0].raw_age==0&&!v->channels[0].filtered,"fault history not control");
    v=inspect_mock_sensor_health(capture_mock_sensor_health(sensor,9));
    check(v&&v->channels[1].quality==SampleStatus::stale&&v->channels[1].raw_age==6&&!v->channels[1].filtered,"stale history not control");
    v=inspect_mock_sensor_health(capture_mock_sensor_health(sensor,8));
    check(v&&v->status==SnapshotStatus::clock_invalid&&v->channels[0].last_raw&&!v->channels[0].raw_age&&!v->channels[0].filtered,"invalid clock no age");
    check(sensor.restart({1,2,4},10)==RestartStatus::restarted,"epoch restart");
    v=inspect_mock_sensor_health(capture_mock_sensor_health(sensor,10));
    check(v&&v->context.epoch==SensorEpoch{1,2,4}&&!v->channels[0].last_raw&&!v->channels[1].last_raw,"new epoch drops history");
    MockSensor invalid({});v=inspect_mock_sensor_health(capture_mock_sensor_health(invalid,0));
    check(v&&v->status==SnapshotStatus::configuration_invalid&&!v->context.epoch&&!v->channels[0].last_raw,"invalid configuration explicit");
    MockSensor skewed(config);
    check(skewed.submit(sample(SensorRole::chamber,1,1),1)==SampleStatus::valid,"skew chamber");
    check(skewed.submit(sample(SensorRole::element,2,2),2)==SampleStatus::valid,"skew element");
    v=inspect_mock_sensor_health(capture_mock_sensor_health(skewed,2));
    check(v&&v->status==SnapshotStatus::incoherent&&v->channels[0].last_raw&&v->channels[1].last_raw&&!v->channels[0].filtered,"incoherent raw only");
    std::printf("THERMION_SENSOR_HEALTH_BINDING %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
