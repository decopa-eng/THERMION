#include "thm/simulated_update_executor.hpp"
#include "thm/maintenance_config_owner.hpp"
#include "thm/maintenance_intent_owner.hpp"
#include "thm/maintenance_admission_owner.hpp"
#include "thm/mock_sensor.hpp"
namespace {
namespace c=thm::candidate;
// Public test vector from the existing independently signed RAM simulation
// suite. These are not production keys, firmware, or hardware observations.
constexpr c::ImagePublicKey key{0xd7,0x5a,0x98,0x01,0x82,0xb1,0x0a,0xb7,0xd5,0x4b,0xfe,0xd3,0xc9,0x64,0x07,0x3a,0x0e,0xe1,0x72,0xf3,0xda,0xa6,0x23,0x25,0xaf,0x02,0x1a,0x68,0xf7,0x07,0x51,0x1a};
constexpr c::ImageDigest digest{0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
constexpr c::ImageDigest old_digest{0xcb,0xa0,0x6b,0x57,0x36,0xfa,0xf6,0x7e,0x54,0xb0,0x7b,0x56,0x1e,0xae,0x94,0x39,0x5e,0x77,0x4c,0x51,0x7a,0x7d,0x91,0x0a,0x54,0x36,0x9e,0x12,0x63,0xcc,0xfb,0xd4};
constexpr c::ImageSignature signature{0x46,0x5e,0x3e,0xa2,0x49,0x64,0x03,0x7f,0xad,0x12,0xf2,0x2e,0x2d,0xc3,0xa9,0x79,0xc4,0x84,0x04,0x6c,0xce,0x56,0x40,0xb6,0xf1,0xb8,0xf9,0x2e,0xa4,0x98,0xd5,0xf6,0x3f,0xd2,0x11,0x54,0xe8,0xd0,0x60,0x0d,0x5f,0x75,0xbb,0xc2,0xcb,0x41,0x73,0x1b,0x5b,0xed,0xab,0xd4,0x4e,0x73,0x1b,0x35,0x7d,0xe3,0x7b,0xea,0xb7,0x4b,0xf4,0x07};
constexpr c::BootIdentity initial{1,c::BootSlot::a,old_digest};
constexpr c::SignedImageManifest manifest{7,3,{digest,3,c::BootSlot::b,4},initial};
constexpr c::ImageTrustPolicy policy{key,7,4,3,16};
constexpr std::array<std::uint8_t,3> original{'o','l','d'},image{'a','b','c'};
constexpr thm::MockSensorConfig sensor_config{11,22,{1,2,3},5,1};
using E=thm::MockEvidence;
struct Fixture {
    thm::MockModes modes{3};
    thm::MockSafety safety{{sensor_config,3,100,100}};
    thm::MockSensor sensor{sensor_config};
    c::MaintenanceModeEvidence mode{{0,3,true,true},true,true};
    c::MaintenanceSafetyEvidence safe{};
    c::MaintenanceIntentOwner intents{modes,{this,[](void* p) noexcept -> std::optional<c::MaintenanceModeEvidence>{
        return static_cast<Fixture*>(p)->mode;
    }}};
    c::MaintenanceAdmissionOwner admission{safety,{this,[](void* p) noexcept -> std::optional<c::MaintenanceSafetyEvidence>{
        return static_cast<Fixture*>(p)->safe;
    }}};
    c::UpdateRequest request{{1,0,3,10},manifest.image,initial};
    c::MaintenanceConfigRecord record{3,2,42};
    c::MaintenanceConfigOwner config{{this,[](void* p) noexcept -> std::optional<c::MaintenanceConfigRecord>{
        return static_cast<Fixture*>(p)->record;
    },nullptr},{request.image,request.rollback,{1,2},{1,2},2}};
    c::SimulatedUpdateExecutor<8> executor{policy,initial,original,intents.port(),admission.port(),config.port()};
    [[nodiscard]] bool tick(c::Tick now,std::uint64_t sequence) noexcept {
        mode.mode.now=now;
        if(sensor.submit({thm::SensorRole::chamber,11,sensor_config.epoch,sequence,sequence,now,
                          thm::Acquisition::valid,20,1},now)!=thm::SampleStatus::valid||
           sensor.submit({thm::SensorRole::element,22,sensor_config.epoch,sequence,sequence,now,
                          thm::Acquisition::valid,20,1},now)!=thm::SampleStatus::valid)return false;
        const auto view=modes.observe(mode.mode);
        safe.safety={now,sensor.snapshot(now),3,view.generation,view.stop_asserted(),
            E::satisfied,E::satisfied,E::satisfied,E::satisfied,E::satisfied,E::satisfied};
        safe.heat_authority_revoked=safe.backend_quiescent=E::satisfied;
        return view.ready&&view.stop_asserted()&&!view.terminal;
    }
    [[nodiscard]] bool prepare() noexcept {
        if(!tick(0,1)||!config.reload(0))return false;
        request.intent.mode_generation=modes.view().generation;
        // Verified image alone cannot admit a lease.
        if(executor.begin(request,{manifest,signature,image},0))return false;
        return intents.request(request.intent,0)==request.intent;
    }
};
}
// Isolated RAM-only qualification with actual mode and safety owners.
// Synthetic samples never enter the application's physical evidence path.
[[gnu::noinline]] static int rollback_case() noexcept {
    Fixture f;
    if(!f.prepare())return 26;
    f.safe.backend_quiescent=E::unknown;
    if(f.executor.begin(f.request,{manifest,signature,image},0))return 26;
    f.safe.backend_quiescent=E::satisfied;
    auto t=f.executor.begin(f.request,{manifest,signature,image},0);
    if(!t||!f.tick(1,2)||!f.executor.write(*t,0,image.size(),1)||!f.executor.finish(*t,1)||
       f.executor.status(1).phase!=c::MaintenancePhase::selected||
       !f.executor.boot_candidate(5,2)||
       f.executor.status(2).phase!=c::MaintenancePhase::running_pending||
       !f.executor.assess(c::SimBootVerdict::failed,3)||
       f.executor.status(3).phase!=c::MaintenancePhase::rolled_back||
       f.executor.running()!=c::BootIdentity{3,c::BootSlot::a,old_digest}||
       f.executor.written()!=0)return 26;
    return 0;
}
[[gnu::noinline]] static int revoked_case(bool safety_lost) noexcept {
    Fixture f;
    if(!f.prepare())return 26;
    auto t=f.executor.begin(f.request,{manifest,signature,image},0);
    if(!t||!f.tick(1,2)||!f.executor.write(*t,0,1,1))return 26;
    if(safety_lost)f.safe.backend_quiescent=E::unknown;
    else {f.modes.stop();if(!f.tick(2,3))return 26;}
    const c::Tick now=safety_lost?1:2;
    if(f.executor.write(*t,1,2,now)||f.executor.phase()!=c::SimUpdatePhase::aborted||
       f.executor.status(now).phase!=c::MaintenancePhase::drained_released||
       f.executor.running()!=initial||f.executor.written()!=0)return 26;
    return 0;
}
[[gnu::noinline]] int candidate_update_fixture() noexcept {
    if(auto r=rollback_case();r)return r;
    if(auto r=revoked_case(false);r)return r;
    return revoked_case(true);
}
