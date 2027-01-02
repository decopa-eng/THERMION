#include "selected_status_fixture.hpp"
#include "fixture_abort.hpp"
#include "signed_http_exchange.hpp"
#include "owned_loopback_exchange.hpp"
#include "loopback_listener.hpp"
#include "unverified_http_reply.hpp"
#include "signed_reply_verifier.hpp"
#include "signed_reply_server.hpp"
#include "challenge_client.hpp"
#include "layout_evidence.hpp"
#include "challenge_tcp.hpp"
#include "challenge_listener.hpp"
#include "platform_entropy.hpp"
#include "platform_clock.hpp"
#include "native_socket_boundary.hpp"
#include "station_network_events.hpp"
#include "peer_provision.hpp"
#include "host_checkpoint_file.hpp"
#include "blob_checkpoint.hpp"
#include "durable_local_service.hpp"
#include "candidate_application.hpp"
#include "network_owner_loop.hpp"
#include "selected_runtime.hpp"
#include "selected_safety_regression_checks.hpp"
#include "selected_local_presentation_checks.hpp"
#include "selected_application_checks.hpp"
#include "selected_connectivity_checks.hpp"
#include <tuple>
#include "selected_boot_metrics.hpp"
#include "nvs_local_storage.hpp"
#include "nvs_wifi_profile.hpp"
#include "station_trial_driver.hpp"
#include "sealed_wifi_credentials.hpp"
#include "nvs_printer_trust.hpp"
#include "wifi_device_key.hpp"
#include "sdk_boot_observation.hpp"
#include "signed_boot_attestation.hpp"
#include "nvs_installed_manifest.hpp"
#include "nvs_ota_selection_journal.hpp"
#include "boot_confirmation.hpp"
#include "signed_ota_archive.hpp"
#include "ota_archive_issuer.hpp"
#include "host_ota_archive.hpp"
#include "nvs_boot_runtime.hpp"
#include <arpa/inet.h>
#include <fcntl.h>
#include <algorithm>
#include <limits>
#include <type_traits>
#include <utility>
#include <poll.h>
#include <cerrno>
#include <string_view>
#include "thm/api_wire.hpp"
#include <sys/socket.h>
#include <unistd.h>
#include <string>
#include "thm/api_signature_grant.hpp"
#include "thm/api_credential_owner.hpp"
#include "thm/native_api_ingress.hpp"
#include "thm/remote_stop_owner.hpp"
#include "thm/api_mode_status_owner.hpp"
#include "thm/network_session_owner.hpp"
#include "thm/network_status_owner.hpp"
#include <openssl/evp.h>
#include <memory>
#include <cstdio>
#include <cstdlib>
#include <barrier>
#include <thread>
#include <chrono>
#include <fstream>
using namespace thm::candidate;
#ifdef THERMION_TEST_NVS
// Minimal fault-injection double for the SDK calls, not an NVS emulator.
// Both profiles execute the actual NvsProvisionJournal implementation.
namespace {
struct NvsTestStore {
    std::optional<thm::qualification::CheckpointBytes> saved{},pending{};
    unsigned ro{},rw{},closes{},stages{},commits{};
    nvs_handle_t live{};
    bool missing{},fail_commit{};
    void* change_context{};
    void (*before_writable)(void*) noexcept{};
};
NvsTestStore* nvs_test_store{};
struct LocalNvsTestStore {
    // Independently written canonical initial records, not adapter encoder output.
    std::array<std::uint8_t,18> pref{'T','H','P','1',0,0,0,1,0,0,0,0,0,0,0,1,1,1};
    std::array<std::uint8_t,28> fault{'T','H','F','1',0,0,0,1,0,0,0,0,0,0,0,17,0,0,0,0,0,0,0,1,0,0,0,0};
    std::array<std::uint8_t,28> pending{};
    std::size_t pending_size{};
    unsigned ro{},rw{},closes{},stages{},commits{};
    nvs_handle_t live{};
    bool missing_pref{},fail_commit{},change_on_rw{},false_ack{};
};
LocalNvsTestStore* local_nvs_test_store{};
struct WifiNvsTestStore {
    std::array<std::uint8_t,20> saved{'T','H','W','1',0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,10},pending{};
    unsigned ro{},rw{},closes{},writes{},commits{};
    nvs_handle_t live{};
    bool missing{},changed_on_rw{},fail_commit{},false_ack{},staged{},boot_epoch{},close_drift{},reopen_missing{},nested_ro{};
};
WifiNvsTestStore* wifi_nvs_test_store{};
struct SealedWifiNvsTestStore {
    thm::qualification::SealedWifiCredentialBytes record{};
    unsigned reads{},opens{},closes{},writes{},commits{};
    bool live{},missing{},short_read{},allow_write{},writable{},fail_commit{},false_ack{},drift_on_rw{},close_drift{};
    std::optional<thm::qualification::SealedWifiCredentialBytes> pending{};
};
SealedWifiNvsTestStore* sealed_wifi_nvs_test_store{};
struct PrinterTrustNvsTestStore {
    thm::qualification::PrinterTrustBytes saved{};
    std::optional<thm::qualification::PrinterTrustBytes> pending{};
    unsigned ro{},rw{},writes{},commits{},closes{};
    nvs_handle_t live{};
    bool missing{},short_read{},fail_commit{},false_ack{};
};
PrinterTrustNvsTestStore* printer_trust_nvs_test_store{};
struct ManifestNvsTestStore {
    std::optional<thm::qualification::InstalledManifestBytes> a{},b{};
    unsigned ro{},rw{},reads{},closes{},writes{};
    nvs_handle_t live{};
    bool missing{},short_read{},allow_write{},drift{},fail_commit{},false_ack{};
    std::optional<thm::qualification::InstalledManifestBytes> pending{};
    bool pending_b{};
    unsigned commits{};
    bool journal{},journal_close_drift{},archive{},manifest_close_drift{},manifest_prior_drift{},manifest_reopen_missing{};
    std::optional<thm::qualification::OtaArchiveProof> archive_proof{},archive_pending{};
    std::optional<thm::qualification::OtaSelectionJournalBytes> journal_record{},journal_pending{};
};
ManifestNvsTestStore* manifest_nvs_test_store{};
}
esp_err_t nvs_open_from_partition(char const* partition,char const* name,nvs_open_mode_t mode,nvs_handle_t* out){
    if(std::string_view(name)=="printer_trust"){
        if(!printer_trust_nvs_test_store||std::string_view(partition)!="thm_local"||!out)return 1;
        auto& x=*printer_trust_nvs_test_store;
        if(x.live||x.missing)return 1;
        if(mode==NVS_READONLY){++x.ro;x.live=10;}
        else if(mode==NVS_READWRITE){++x.rw;x.live=11;}else return 1;
        *out=x.live;return ESP_OK;
    }
    if(std::string_view(name)=="wifi_secret"){
        if(!sealed_wifi_nvs_test_store||std::string_view(partition)!="thm_local"||!out)return 1;
        auto& x=*sealed_wifi_nvs_test_store;++x.opens;
        if(x.live||x.missing||(mode!=NVS_READONLY&&(mode!=NVS_READWRITE||!x.allow_write)))return 1;
        x.writable=mode==NVS_READWRITE;
        if(x.writable&&x.drift_on_rw)x.record.back()^=1;
        x.live=true;*out=9;return ESP_OK;
    }
    if(manifest_nvs_test_store){
        auto& x=*manifest_nvs_test_store;
        if(std::string_view(partition)!="thm_local"||std::string_view(name)!=(x.archive?"ota_archive":x.journal?"ota_select":"boot_manifest")||x.live||!out||x.missing)return 1;
        if(mode==NVS_READONLY){++x.ro;if(x.manifest_reopen_missing&&x.ro>1)return 1;*out=x.live=7;return ESP_OK;}
        ++x.rw;if(!x.allow_write)return 1;
        if(x.drift&&x.a)(*x.a)[0]^=1;
        if(x.drift&&x.journal_record)(*x.journal_record)[0]^=1;
        if(x.drift&&x.archive_proof)(*x.archive_proof)[0]^=1;
        *out=x.live=8;return ESP_OK;
    }
    if(wifi_nvs_test_store){
        auto& x=*wifi_nvs_test_store;
        if(std::string_view(partition)!="thm_local"||std::string_view(name)!=(x.boot_epoch?"boot_epoch":"wifi_profile")||!out)return 1;
        // ESP NVS allows an independent RO handle while an existing
        // profile owner retains its RW handle. Keep their lifetimes separate.
        if(x.live){
            if(x.boot_epoch||x.live!=6||x.nested_ro||mode!=NVS_READONLY)return 1;
            ++x.ro;if(x.missing||(x.reopen_missing&&x.commits))return 1;
            x.nested_ro=true;*out=5;return ESP_OK;
        }
        if(mode==NVS_READONLY){++x.ro;if(x.reopen_missing&&x.commits)return 1;x.live=5;}
        else if(mode==NVS_READWRITE){++x.rw;x.live=6;if(x.changed_on_rw)x.saved[11]=2;}
        else return 1;
        *out=x.live;return ESP_OK;
    }
    if(local_nvs_test_store){
        auto& x=*local_nvs_test_store;
        if(std::string_view(partition)!="thm_local"||std::string_view(name)!="records"||x.live||!out)return 1;
        if(mode==NVS_READONLY){++x.ro;x.live=3;}
        else if(mode==NVS_READWRITE){++x.rw;x.live=4;if(x.change_on_rw)x.pref[15]=2;}
        else return 1;
        *out=x.live;return ESP_OK;
    }
    auto& x=*nvs_test_store;
    if(std::string_view(partition)!="thm_trust"||std::string_view(name)!="peer"||x.live||!out)return 1;
    if(mode==NVS_READONLY){++x.ro;if(x.missing)return 1;x.live=1;}
    else if(mode==NVS_READWRITE){
        ++x.rw;if(x.before_writable)x.before_writable(x.change_context);
        if(x.missing)return 1;
        x.live=2;
    }else return 1;
    *out=x.live;return ESP_OK;
}
void nvs_close(nvs_handle_t handle){
    if(handle==10||handle==11){
        auto& x=*printer_trust_nvs_test_store;
        if(x.live!=handle)::thm::qualification::test_diagnostic::abort_at();
        x.live=0;x.pending.reset();++x.closes;return;
    }
    if(handle==9){auto& x=*sealed_wifi_nvs_test_store;if(!x.live)::thm::qualification::test_diagnostic::abort_at();
        if(x.writable&&x.close_drift&&x.commits)x.record.back()^=1;
        x.live=x.writable=false;x.pending.reset();++x.closes;return;}
    if(manifest_nvs_test_store){
        auto& x=*manifest_nvs_test_store;
        if(!handle||handle!=x.live)::thm::qualification::test_diagnostic::abort_at();
        if(handle==8&&x.manifest_close_drift&&x.b)(*x.b)[0]^=1;
        if(handle==8&&x.manifest_prior_drift&&x.a)(*x.a)[0]^=1;
        if(handle==8&&x.journal_close_drift&&x.journal_record&&x.commits)(*x.journal_record)[0]^=1;
        if(handle==8&&x.journal_close_drift&&x.archive_proof&&x.commits)(*x.archive_proof)[0]^=1;
        ++x.closes;x.live=0;x.pending.reset();x.journal_pending.reset();x.archive_pending.reset();return;
    }
    if(wifi_nvs_test_store){
        auto& x=*wifi_nvs_test_store;
        if(handle==5&&x.nested_ro){x.nested_ro=false;++x.closes;return;}
        if(!handle||handle!=x.live||x.nested_ro)::thm::qualification::test_diagnostic::abort_at();
        if(handle==6&&x.close_drift&&x.commits)x.saved[19]^=1;
        ++x.closes;x.live=0;x.staged=false;return;
    }
    if(local_nvs_test_store){
        auto& x=*local_nvs_test_store;
        if(!handle||handle!=x.live)::thm::qualification::test_diagnostic::abort_at();
        ++x.closes;x.live=0;x.pending_size=0;return;
    }
    auto& x=*nvs_test_store;
    if(!handle||handle!=x.live)::thm::qualification::test_diagnostic::abort_at();
    ++x.closes;x.live=0;x.pending.reset();
}
esp_err_t nvs_get_blob(nvs_handle_t handle,char const* key_name,void* out,std::size_t* size){
    if(handle==10||handle==11){
        auto& x=*printer_trust_nvs_test_store;
        if(x.live!=handle||x.missing||std::string_view(key_name)!="profile"||!out||!size||*size<x.saved.size())return 1;
        std::copy(x.saved.begin(),x.saved.end(),static_cast<std::uint8_t*>(out));
        *size=x.saved.size()-(x.short_read?1U:0U);return ESP_OK;
    }
    if(handle==9){
        auto& x=*sealed_wifi_nvs_test_store;++x.reads;
        if(!x.live||std::string_view(key_name)!="sealed"||!out||!size||*size<x.record.size())return 1;
        std::copy(x.record.begin(),x.record.end(),static_cast<std::uint8_t*>(out));
        *size=x.record.size()-(x.short_read?1U:0U);return ESP_OK;
    }
    if(manifest_nvs_test_store){
        auto& x=*manifest_nvs_test_store;++x.reads;
        if(!handle||handle!=x.live||!out||!size)return 1;
        const auto key=std::string_view(key_name);
        if(x.archive){
            if(key!="ack"||!x.archive_proof||*size<x.archive_proof->size())return 1;
            std::copy(x.archive_proof->begin(),x.archive_proof->end(),static_cast<std::uint8_t*>(out));
            *size=x.archive_proof->size()-(x.short_read?1U:0U);return ESP_OK;
        }
        if(x.journal){
            if(key!="transaction"||!x.journal_record||*size<x.journal_record->size())return 1;
            std::copy(x.journal_record->begin(),x.journal_record->end(),static_cast<std::uint8_t*>(out));
            *size=x.journal_record->size()-(x.short_read?1U:0U);return ESP_OK;
        }
        if(key!="slot_a"&&key!="slot_b")return 1;
        auto const& record=key=="slot_a"?x.a:x.b;
        if(!record)return ESP_ERR_NVS_NOT_FOUND;
        if(*size<record->size())return 1;
        std::copy(record->begin(),record->end(),static_cast<std::uint8_t*>(out));
        *size=record->size()-(x.short_read?1U:0U);return ESP_OK;
    }
    if(wifi_nvs_test_store){
        auto& x=*wifi_nvs_test_store;
        if(!handle||(handle!=x.live&&!(handle==5&&x.nested_ro))||
           std::string_view(key_name)!=(x.boot_epoch?"generation":"selected")||x.missing||
           !out||!size||*size<x.saved.size())return 1;
        std::copy(x.saved.begin(),x.saved.end(),static_cast<std::uint8_t*>(out));
        *size=x.saved.size();return ESP_OK;
    }
    if(local_nvs_test_store){
        auto& x=*local_nvs_test_store;
        if(!handle||handle!=x.live||!out||!size)return 1;
        const auto key=std::string_view(key_name);
        std::span<std::uint8_t const> source;
        if(key=="preferences"&&!x.missing_pref)source=x.pref;
        else if(key=="fault_history")source=x.fault;
        else return 1;
        if(*size<source.size())return 1;
        std::copy(source.begin(),source.end(),static_cast<std::uint8_t*>(out));
        *size=source.size();return ESP_OK;
    }
    auto& x=*nvs_test_store;
    if(!handle||handle!=x.live||std::string_view(key_name)!="peer_cp"||!x.saved||
       !out||!size||*size<x.saved->size())return 1;
    std::copy(x.saved->begin(),x.saved->end(),static_cast<std::uint8_t*>(out));
    *size=x.saved->size();return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t handle,char const* key_name,void const* input,std::size_t size){
    if(handle==11){
        auto& x=*printer_trust_nvs_test_store;
        if(x.live!=handle||std::string_view(key_name)!="profile"||!input||size!=x.saved.size())return 1;
        ++x.writes;x.pending.emplace();std::copy_n(static_cast<std::uint8_t const*>(input),size,x.pending->begin());return ESP_OK;
    }
    if(handle==9){auto& x=*sealed_wifi_nvs_test_store;
        if(!x.live||!x.writable||!input||size!=x.record.size()||std::string_view(key_name)!="sealed")return 1;
        ++x.writes;x.pending.emplace();std::copy_n(static_cast<std::uint8_t const*>(input),size,x.pending->begin());return ESP_OK;}
    if(manifest_nvs_test_store){
        auto& x=*manifest_nvs_test_store;++x.writes;
        const auto key=std::string_view(key_name);
        if(x.archive){
            if(handle!=8||handle!=x.live||!input||key!="ack"||
               size!=thm::qualification::OtaArchiveProof{}.size())return 1;
            x.archive_pending.emplace();
            std::copy_n(static_cast<std::uint8_t const*>(input),size,x.archive_pending->begin());return ESP_OK;
        }
        if(x.journal){
            if(handle!=8||handle!=x.live||!input||key!="transaction"||
               size!=thm::qualification::OtaSelectionJournalBytes{}.size())return 1;
            x.journal_pending.emplace();
            std::copy_n(static_cast<std::uint8_t const*>(input),size,x.journal_pending->begin());return ESP_OK;
        }
        if(handle!=8||handle!=x.live||!input||(key!="slot_a"&&key!="slot_b")||
           size!=thm::qualification::InstalledManifestBytes{}.size())return 1;
        x.pending.emplace();x.pending_b=key=="slot_b";
        std::copy_n(static_cast<std::uint8_t const*>(input),size,x.pending->begin());return ESP_OK;
    }
    if(wifi_nvs_test_store){
        auto& x=*wifi_nvs_test_store;
        if(handle!=6||handle!=x.live||std::string_view(key_name)!=(x.boot_epoch?"generation":"selected")||!input||size!=x.pending.size())return 1;
        ++x.writes;x.staged=true;
        std::copy_n(static_cast<std::uint8_t const*>(input),size,x.pending.begin());return ESP_OK;
    }
    if(local_nvs_test_store){
        auto& x=*local_nvs_test_store;const auto key=std::string_view(key_name);
        if(handle!=4||handle!=x.live||!input||
           !((key=="preferences"&&size==x.pref.size())||(key=="fault_history"&&size==x.fault.size())))return 1;
        ++x.stages;x.pending_size=size;
        std::copy_n(static_cast<std::uint8_t const*>(input),size,x.pending.begin());return ESP_OK;
    }
    auto& x=*nvs_test_store;
    if(handle!=2||handle!=x.live||std::string_view(key_name)!="peer_cp"||
       !input||size!=thm::qualification::CheckpointBytes{}.size())return 1;
    ++x.stages;x.pending.emplace();
    std::copy_n(static_cast<std::uint8_t const*>(input),size,x.pending->begin());return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t handle){
    if(handle==11){
        auto& x=*printer_trust_nvs_test_store;
        if(x.live!=handle||!x.pending)return 1;
        ++x.commits;if(x.fail_commit)return 1;
        if(!x.false_ack)x.saved=*x.pending;
        x.pending.reset();return ESP_OK;
    }
    if(handle==9){auto& x=*sealed_wifi_nvs_test_store;
        if(!x.live||!x.writable||!x.pending)return 1;
        ++x.commits;if(x.fail_commit)return 1;
        if(!x.false_ack)x.record=*x.pending;
        x.pending.reset();return ESP_OK;}
    if(manifest_nvs_test_store){
        auto& x=*manifest_nvs_test_store;
        if(x.archive){
            if(handle!=8||handle!=x.live||!x.archive_pending)return 1;
            ++x.commits;if(x.fail_commit)return 1;
            if(!x.false_ack)x.archive_proof=x.archive_pending;
            x.archive_pending.reset();return ESP_OK;
        }
        if(x.journal){
            if(handle!=8||handle!=x.live||!x.journal_pending)return 1;
            ++x.commits;if(x.fail_commit)return 1;
            if(!x.false_ack)x.journal_record=x.journal_pending;
            x.journal_pending.reset();return ESP_OK;
        }
        if(handle!=8||handle!=x.live||!x.pending)return 1;
        ++x.commits;if(x.fail_commit)return 1;
        if(!x.false_ack)(x.pending_b?x.b:x.a)=x.pending;
        x.pending.reset();return ESP_OK;
    }
    if(wifi_nvs_test_store){
        auto& x=*wifi_nvs_test_store;
        if(handle!=6||handle!=x.live||!x.staged)return 1;
        ++x.commits;if(x.fail_commit)return 1;
        if(!x.false_ack)x.saved=x.pending;
        x.staged=false;return ESP_OK;
    }
    if(local_nvs_test_store){
        auto& x=*local_nvs_test_store;
        if(handle!=4||handle!=x.live||!x.pending_size)return 1;
        ++x.commits;if(x.fail_commit)return 1;
        if(!x.false_ack){
            if(x.pending_size==x.pref.size())std::copy_n(x.pending.begin(),x.pref.size(),x.pref.begin());
            else if(x.pending_size==x.fault.size())std::copy_n(x.pending.begin(),x.fault.size(),x.fault.begin());
            else return 1;
        }
        x.pending_size=0;return ESP_OK;
    }
    auto& x=*nvs_test_store;
    if(handle!=2||handle!=x.live||!x.pending)return 1;
    ++x.commits;if(x.fail_commit)return 1;
    x.saved=x.pending;x.pending.reset();return ESP_OK;
}
#endif
namespace {
unsigned n{},failed{};
void check(bool b,char const* label){++n;if(!b){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
using L=TransportLane;using O=ApiOutcome;using R=SessionResult;
// Public RFC 8032 test key; never a production credential.
constexpr AuthKey seed{0x9d,0x61,0xb1,0x9d,0xef,0xfd,0x5a,0x60,0xba,0x84,0x4a,0xf4,0x92,0xec,0x2c,0xc4,0x44,0x49,0xc5,0x69,0x7b,0x32,0x69,0x19,0x70,0x3b,0xac,0x03,0x1c,0xae,0x7f,0x60};
constexpr AuthKey key{0xd7,0x5a,0x98,0x01,0x82,0xb1,0x0a,0xb7,0xd5,0x4b,0xfe,0xd3,0xc9,0x64,0x07,0x3a,0x0e,0xe1,0x72,0xf3,0xda,0xa6,0x23,0x25,0xaf,0x02,0x1a,0x68,0xf7,0x07,0x51,0x1a};
constexpr AuthEpoch epoch{1,2,3};
SignedApiProof sign(ApiRequest r,std::uint64_t generation=1,AuthEpoch e=epoch){
    SignedApiProof p{generation,e,r,{}};auto bytes=encode_auth(p);
    std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)> k(EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519,nullptr,seed.data(),seed.size()),EVP_PKEY_free);
    std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
    std::size_t size=p.signature.size();
    if(!k||!ctx||EVP_DigestSignInit(ctx.get(),nullptr,nullptr,nullptr,k.get())!=1||EVP_DigestSign(ctx.get(),p.signature.data(),&size,bytes.data(),bytes.size())!=1||size!=p.signature.size())::thm::qualification::test_diagnostic::abort_at();
    return p;
}

using P=SignedSocketProgress;
struct Pair {
    int fd[2]{-1,-1};
    Pair(){if(socketpair(AF_UNIX,SOCK_STREAM,0,fd))::thm::qualification::test_diagnostic::abort_at();}
    ~Pair(){for(auto f:fd)if(f>=0)close(f);}
    Pair(Pair const&)=delete;Pair& operator=(Pair const&)=delete;
    bool send_bytes(std::string_view bytes){
        while(!bytes.empty()){auto n=send(fd[1],bytes.data(),bytes.size(),MSG_NOSIGNAL);if(n<=0)return false;bytes.remove_prefix(static_cast<std::size_t>(n));}
        return true;
    }
};
std::string frame(SignedApiProof const& proof){
    auto body=encode_web_ui_proof(proof);if(!body)::thm::qualification::test_diagnostic::abort_at();
    std::string s="POST /v2/api HTTP/1.1\r\nHost: thermion.local\r\nContent-Type: application/octet-stream\r\nContent-Length: 122\r\n\r\n";
    s.append(reinterpret_cast<char const*>(body->bytes.data()),body->size);return s;
}

using thm::qualification::SignedHttpExchange;
using X=thm::qualification::ExchangeProgress;
std::string read_reply(int fd){
    std::array<char,256> bytes{};auto k=recv(fd,bytes.data(),bytes.size(),MSG_DONTWAIT);
    if(k<0){check(errno==EAGAIN||errno==EWOULDBLOCK,"empty receive");return {};}
    return {bytes.data(),static_cast<std::size_t>(k)};
}
void exercise(){
    NetworkStatusOwner wifi(20);ApiCredentialOwner store;thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    SignedHttpExchange owner(wifi.port(),store.port(),status.port(),modes,5);
    NetworkIdentity id{1,1};SessionToken t{L::http,id,1,1};
    check(wifi.submit({id,1,0,LinkPhase::addressed},0),"network");
    check(store.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"credential");
    thm::ModeEvidence ev{0,7,true,true};auto ready=modes.observe(ev);
    check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==thm::ModeResult::admitted_mock&&status.capture(ev),"mode");
    constexpr std::string_view header="HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: ";
    auto deliver=[&](ApiOperation op,bool bad,X expected){
        Pair p;auto proof=sign({t,op,op==ApiOperation::stop?modes.view().generation:0,5});
        if(bad)proof.signature[0]^=1;
        check(owner.begin(p.fd[0],t,5,0),"begin");
        check(owner.step(0)==X::pending&&read_reply(p.fd[1]).empty(),"no pre-input reply");
        auto bytes=frame(proof);check(p.send_bytes(bytes)&&owner.step(0)==X::pending&&read_reply(p.fd[1]).empty(),"no pre-EOF reply");
        check(shutdown(p.fd[1],SHUT_WR)==0,"half close");
        check(owner.step(0)==expected,"result");
        auto r=read_reply(p.fd[1]);
        check(owner.step(0)==X::closed_without_reply&&read_reply(p.fd[1]).empty()&&!owner.begin(p.fd[0],t,5,0),"no repeat");
        ++t.operation;return r;
    };
    std::string expected(header);expected+="28\r\n\r\n";
    std::array<char,28> body{};body[0]=2;body[1]=1;body[2]=3;body[3]=5;body[11]=static_cast<char>(modes.view().generation);body[27]=9;
    expected.append(body.data(),body.size());
    auto status_wire=deliver(ApiOperation::status,false,X::replied);
    check(status_wire==expected,"exact binary status response");
    auto decode=thm::qualification::decode_unverified_http_reply(
        {reinterpret_cast<std::uint8_t const*>(status_wire.data()),status_wire.size()},ApiOperation::status,true);
    check(decode&&decode->claim==thm::qualification::ClaimedReply::status&&decode->intent==3&&decode->flags==5&&
          decode->generation==modes.view().generation&&decode->captured_at==0&&decode->expiry==9,"actual unverified status decode");
    check(deliver(ApiOperation::stop,true,X::closed_without_reply).empty()&&!modes.view().stop_asserted(),"bad signature no reply or STOP");
    expected=std::string(header)+"2\r\n\r\n";expected.push_back(2);expected.push_back(2);
    auto stop_wire=deliver(ApiOperation::stop,false,X::replied);
    check(stop_wire==expected&&modes.view().stop_asserted(),"mock STOP receipt");
    decode=thm::qualification::decode_unverified_http_reply(
        {reinterpret_cast<std::uint8_t const*>(stop_wire.data()),stop_wire.size()},ApiOperation::stop,true);
    check(decode&&decode->claim==thm::qualification::ClaimedReply::mock_stop,"actual unverified STOP decode");
    check(status.capture(ev),"capture stopped");
    {Pair p;check(owner.begin(p.fd[0],t,5,0)&&owner.cancel()&&!owner.begin(p.fd[0],t,5,0),"cancel consumes operation");++t.operation;}
    {Pair p;int capacity=2048;
     check(setsockopt(p.fd[0],SOL_SOCKET,SO_SNDBUF,&capacity,sizeof(capacity))==0,"small send buffer");
     std::array<char,1024> padding{};bool full=false;
     for(unsigned i=0;i<128;++i){
         auto n=send(p.fd[0],padding.data(),padding.size(),MSG_DONTWAIT|MSG_NOSIGNAL);
         if(n<0){full=errno==EAGAIN||errno==EWOULDBLOCK;break;}
     }
     check(full,"output buffer full");
     // Fill any residual space with single-byte writes until EAGAIN.
     for(unsigned i=0;i<1024;++i){
         auto n=send(p.fd[0],padding.data(),1,MSG_DONTWAIT|MSG_NOSIGNAL);
         if(n<0)break;
     }
     auto bytes=frame(sign({t,ApiOperation::status,0,5}));
     check(owner.begin(p.fd[0],t,5,0)&&p.send_bytes(bytes)&&owner.step(0)==X::pending&&shutdown(p.fd[1],SHUT_WR)==0,"blocked writer request");
     check(owner.step(0)==X::write_failed&&owner.step(0)==X::closed_without_reply&&!owner.begin(p.fd[0],t,5,0),"failed write terminal");++t.operation;}
    {Pair p;auto bytes=frame(sign({t,ApiOperation::status,0,5}));
     check(owner.begin(p.fd[0],t,5,0)&&p.send_bytes(bytes)&&owner.step(0)==X::pending,"staged valid");
     check(store.revoke(1,true)&&shutdown(p.fd[1],SHUT_WR)==0,"revoke");
     check(owner.step(0)==X::closed_without_reply&&read_reply(p.fd[1]).empty(),"revoked silence");++t.operation;}
    auto next_epoch=epoch;next_epoch[0]=4;
    check(store.install({3,key,next_epoch,id,L::http,1,10,true,true},2,true),"new generation");
    {Pair p;auto bytes=frame(sign({t,ApiOperation::status,0,5},3,next_epoch));
     check(owner.begin(p.fd[0],t,5,0)&&p.send_bytes(bytes)&&owner.step(0)==X::pending,"staged new");
     check(wifi.submit({{1,2},2,1,LinkPhase::addressed},1)&&shutdown(p.fd[1],SHUT_WR)==0,"address changed");
     check(owner.step(1)==X::closed_without_reply&&read_reply(p.fd[1]).empty(),"retired identity silence");}
}
void credential_binding(){
    NetworkStatusOwner wifi(20);ApiCredentialOwner store;thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    SignedHttpExchange owner(wifi.port(),store.port(),status.port(),modes,5);
    constexpr NetworkIdentity id{1,1};
    SessionToken t{L::http,id,1,1};
    check(wifi.submit({id,1,0,LinkPhase::addressed},0),"binding network");
    thm::ModeEvidence ev{0,7,true,true};auto ready=modes.observe(ev);
    check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==thm::ModeResult::admitted_mock&&status.capture(ev),"binding initial mode");
    {Pair p;check(!owner.begin(p.fd[0],t,5,0),"missing credential refuses begin");}
    check(store.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"binding install");
    {Pair p;check(!owner.begin(p.fd[0],t,5,0),"missing credential burns operation");}
    ++t.operation;
    auto next_epoch=epoch;next_epoch[0]=4;
    {
        Pair p;check(owner.begin(p.fd[0],t,5,0),"old generation begin");
        // Request signed by the replacement credential, not the one bound at begin.
        auto request=frame(sign({t,ApiOperation::stop,modes.view().generation,5},2,next_epoch));
        check(p.send_bytes(request)&&owner.step(0)==X::pending,"new signature staged under old generation");
        check(store.install({2,key,next_epoch,id,L::http,1,10,true,true},1,true),"replace without revoke");
        check(shutdown(p.fd[1],SHUT_WR)==0&&owner.step(0)==X::closed_without_reply,"rotation retires before dispatch");
        check(!modes.view().stop_asserted()&&read_reply(p.fd[1]).empty(),"replacement STOP cannot apply");
        check(!owner.begin(p.fd[0],t,5,0),"rotated operation burned");
    }
    ++t.operation;
    {
        Pair p;auto request=frame(sign({t,ApiOperation::stop,modes.view().generation,5},2,next_epoch));
        check(owner.begin(p.fd[0],t,5,0)&&p.send_bytes(request)&&owner.step(0)==X::pending,"fresh replacement operation");
        check(shutdown(p.fd[1],SHUT_WR)==0&&owner.step(0)==X::replied&&modes.view().stop_asserted(),"replacement on fresh socket succeeds");
        check(!read_reply(p.fd[1]).empty(),"fresh response");
    }
    ++t.operation;
    {
        Pair p;check(owner.begin(p.fd[0],t,12,0),"begin before credential expiry");
        check(owner.step(10)==X::closed_without_reply&&!owner.begin(p.fd[0],t,12,10),"expiry burns operation");
    }
    check(owner.step(9)==X::closed_without_reply,"clock regression after retirement");
    auto last_epoch=next_epoch;last_epoch[0]=5;
    check(store.install({3,key,last_epoch,id,L::http,1,20,true,true},2,true),"install after clock regression");
    ++t.operation;
    {Pair p;check(!owner.begin(p.fd[0],t,15,11),"terminal clock cannot reopen");}
}
using thm::qualification::OwnedStream;
using thm::qualification::OwnedLoopbackExchange;
static_assert(!std::is_copy_constructible_v<OwnedStream>);
static_assert(!std::is_copy_constructible_v<OwnedLoopbackExchange>);
struct TcpPair {
    int client{-1},server{-1};
    TcpPair(){
        int listener=socket(AF_INET,SOCK_STREAM,0);client=socket(AF_INET,SOCK_STREAM,0);
        sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        socklen_t len=sizeof(addr);
        if(listener<0||client<0||bind(listener,reinterpret_cast<sockaddr*>(&addr),len)||
           listen(listener,1)||getsockname(listener,reinterpret_cast<sockaddr*>(&addr),&len)||
           connect(client,reinterpret_cast<sockaddr*>(&addr),len))::thm::qualification::test_diagnostic::abort_at();
        server=accept(listener,nullptr,nullptr);close(listener);if(server<0)::thm::qualification::test_diagnostic::abort_at();
        timeval timeout{1,0};if(setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout)))::thm::qualification::test_diagnostic::abort_at();
    }
    ~TcpPair(){if(client>=0)close(client);if(server>=0)close(server);}
    OwnedStream release(){int fd=server;server=-1;return OwnedStream(fd);}
    bool send_request(std::string_view bytes){
        while(!bytes.empty()){
            auto n=send(client,bytes.data(),bytes.size(),MSG_NOSIGNAL);
            if(n<=0)return false;
            bytes.remove_prefix(static_cast<std::size_t>(n));
        }return true;
    }
    bool readable(int fd){pollfd p{fd,POLLIN,0};return poll(&p,1,500)>0&&(p.revents&(POLLIN|POLLHUP))!=0;}
    bool eof(){
        char c{};return readable(client)&&recv(client,&c,1,MSG_DONTWAIT)==0;
    }
};
bool closed_fd(int fd){return fcntl(fd,F_GETFD)==-1&&errno==EBADF;}
void owned_lifetime(){
    NetworkStatusOwner wifi(20);ApiCredentialOwner store;thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    constexpr NetworkIdentity id{1,1};SessionToken t{L::http,id,1,1};
    check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&store.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"owned setup");
    thm::ModeEvidence ev{0,7,true,true};(void)modes.observe(ev);check(status.capture(ev),"owned status");
    OwnedLoopbackExchange owner(wifi.port(),store.port(),status.port(),modes,5);
    {Pair p;int fd=p.fd[0];p.fd[0]=-1;OwnedStream incoming(fd);
     check(!owner.begin(std::move(incoming),t,5,0)&&!incoming.valid()&&closed_fd(fd),"non IPv4 rejected and closed");}
    {int fd=socket(AF_INET,SOCK_DGRAM,0);if(fd<0)::thm::qualification::test_diagnostic::abort_at();OwnedStream incoming(fd);
     check(!owner.begin(std::move(incoming),t,5,0)&&closed_fd(fd),"datagram closed");}
    {TcpPair p;auto fd=p.server;auto incoming=p.release();
     check(owner.begin(std::move(incoming),t,5,0)&&!incoming.valid(),"transfer");
     TcpPair other;auto second=other.release();
     check(!owner.begin(std::move(second),t,5,0)&&second.valid(),"busy preserves caller ownership");
     check(owner.cancel()&&closed_fd(fd)&&p.eof()&&!owner.cancel(),"cancel closes once");}
    ++t.operation;
    {TcpPair p;auto fd=p.server;auto incoming=p.release();
     check(owner.begin(std::move(incoming),t,5,0)&&owner.step(0)==X::pending,"fresh TCP");
     auto req=frame(sign({t,ApiOperation::status,0,5}));
     check(p.send_request(req)&&shutdown(p.client,SHUT_WR)==0,"TCP request");
     X result=X::pending;for(unsigned i=0;i<8&&result==X::pending;++i){if(!p.readable(fd))break;result=owner.step(0);}
     check(result==X::replied&&closed_fd(fd),"reply closes");
     std::string data;std::array<char,256> buf{};
     bool ended=false;
     for(unsigned i=0;i<4;++i){auto n=recv(p.client,buf.data(),buf.size(),0);if(n<=0){ended=n==0;break;}data.append(buf.data(),static_cast<std::size_t>(n));}
     check(ended&&data.starts_with("HTTP/1.1 200 OK")&&data.size()>28,"reply delivered then EOF");
     check(owner.step(0)==X::closed_without_reply,"terminal no retry");}
    ++t.operation;
    {TcpPair p;auto fd=p.server;auto incoming=p.release();
     check(owner.begin(std::move(incoming),t,5,0)&&owner.step(5)==X::closed_without_reply&&closed_fd(fd)&&p.eof(),"expiry closes");}
    ++t.operation;
    {TcpPair p;auto fd=p.server;auto incoming=p.release();
     check(owner.begin(std::move(incoming),t,9,5),"begin before retirement");
     check(wifi.submit({{1,2},2,6,LinkPhase::addressed},6)&&owner.step(6)==X::closed_without_reply&&closed_fd(fd)&&p.eof(),"network retirement closes");}
    // A separate isolated owner/store for destructor closure.
    {NetworkStatusOwner n(20);ApiCredentialOwner c;thm::MockModes m(7);
     check(n.submit({id,1,0,LinkPhase::addressed},0)&&c.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"destructor setup");
     TcpPair p;auto fd=p.server;
     {OwnedLoopbackExchange inner(n.port(),c.port(),{},m,5);auto incoming=p.release();
      check(inner.begin(std::move(incoming),{L::http,id,1,1},5,0),"destructor active");}
     check(closed_fd(fd)&&p.eof(),"destructor closes");}
}
using thm::qualification::LoopbackListener;
using A=thm::qualification::LocalAccept;
struct LocalClient {
    int fd{-1};
    explicit LocalClient(std::uint16_t port){
        fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
        sockaddr_in address{};address.sin_family=AF_INET;address.sin_port=htons(port);address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        timeval timeout{1,0};
        if(fd<0||setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout))||
           connect(fd,reinterpret_cast<sockaddr*>(&address),sizeof(address)))::thm::qualification::test_diagnostic::abort_at();
    }
    ~LocalClient(){if(fd>=0)close(fd);}
    LocalClient(LocalClient const&)=delete;LocalClient& operator=(LocalClient const&)=delete;
    bool write(std::string_view bytes){
        while(!bytes.empty()){auto k=send(fd,bytes.data(),bytes.size(),MSG_NOSIGNAL);if(k<=0)return false;bytes.remove_prefix(static_cast<std::size_t>(k));}
        return shutdown(fd,SHUT_WR)==0;
    }
    bool closed_without_data(){
        char byte{};
        auto k=recv(fd,&byte,1,0);
        return k==0||(k<0&&errno==ECONNRESET);
    }
    std::string read(){
        std::string result;std::array<char,256> buf{};
        for(unsigned i=0;i<4;++i){auto k=recv(fd,buf.data(),buf.size(),0);if(k==0)return result;if(k<0)break;result.append(buf.data(),static_cast<std::size_t>(k));}
        return "NO_EOF";
    }
};
void listener_lifecycle(){
    NetworkStatusOwner wifi(20);ApiCredentialOwner store;thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    constexpr NetworkIdentity id{1,1};SessionToken t{L::http,id,1,1};
    check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&store.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"listener setup");
    thm::ModeEvidence ev{0,7,true,true};(void)modes.observe(ev);check(status.capture(ev),"listener status");
    LoopbackListener listener(wifi.port(),store.port(),status.port(),modes,5);
    check(listener.open(9,0)&&listener.port()!=0&&!listener.open(9,0),"open once");
    check(listener.accept_once(t,5,0)==A::pending,"no blocking accept");
    check(listener.accept_once(t,10,0)==A::rejected,"operation cannot exceed listener lifetime");
    auto const port=listener.port();
    {
        LocalClient client(port);
        auto accept=listener.accept_once(t,5,0);
        check(accept==A::accepted,"accepted client");
        check(listener.accept_once(t,5,0)==A::rejected,"one active client");
        check(client.write(frame(sign({t,ApiOperation::status,0,5}))),"signed request");
        auto result=X::pending;
        for(unsigned i=0;i<100&&result==X::pending;++i){result=listener.step(0);if(result==X::pending)usleep(1000);}
        check(result==X::replied&&client.read().starts_with("HTTP/1.1 200 OK"),"reply and EOF");
    }
    {
        LocalClient client(port);
        check(listener.accept_once(t,5,0)==A::rejected&&client.read().empty(),"replayed token closes");
    }
    ++t.operation;
    {
        LocalClient client(port);
        check(listener.accept_once(t,5,0)==A::accepted,"next client");
        check(wifi.submit({{1,2},2,1,LinkPhase::addressed},1)&&listener.step(1)==X::closed_without_reply&&client.read().empty(),"network loss closes active and listener");
        check(!listener.port()&&!listener.open(9,1)&&listener.accept_once(t,5,1)==A::retired,"cannot rearm");
    }
    listener.stop();
    {NetworkStatusOwner n(20);ApiCredentialOwner c;thm::MockModes m(7);
     LoopbackListener missing(n.port(),c.port(),{},m,5);
     check(!missing.open(9,0)&&!missing.port(),"no source readiness");}
    {NetworkStatusOwner n(20);ApiCredentialOwner c;thm::MockModes m(7);
     check(n.submit({id,1,0,LinkPhase::addressed},0)&&c.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"expiry setup");
     LoopbackListener exp(n.port(),c.port(),{},m,5);
     check(exp.open(2,0)&&exp.accept_once({L::http,id,1,1},2,2)==A::retired&&!exp.port(),"idle exact expiry");}
    {NetworkStatusOwner n(20);ApiCredentialOwner c;thm::MockModes m(7);
     check(n.submit({id,1,1,LinkPhase::addressed},1)&&c.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"clock setup");
     LoopbackListener reg(n.port(),c.port(),{},m,5);
     check(reg.open(9,1)&&reg.step(0)==X::closed_without_reply&&!reg.port()&&!reg.open(9,2),"clock regression permanent");}
}
void listener_credential_lifetime(){
    constexpr NetworkIdentity id{1,1};
    constexpr SessionToken t{L::http,id,1,1};
    auto fresh_epoch=epoch;fresh_epoch[0]^=0x40;
    for(unsigned scenario=0;scenario<3;++scenario){
        NetworkStatusOwner n(20);ApiCredentialOwner c;thm::MockModes m(7);ApiModeStatusOwner status(m,3);
        check(n.submit({id,1,0,LinkPhase::addressed},0)&&c.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"rotation setup");
        thm::ModeEvidence ev{0,7,true,true};auto ready=m.observe(ev);
        check(m.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==thm::ModeResult::admitted_mock&&status.capture(ev),"rotation mode");
        LoopbackListener listener(n.port(),c.port(),status.port(),m,5);
        check(listener.open(9,0),"rotation listener");
        LocalClient client(listener.port());
        if(scenario==1)check(listener.accept_once(t,5,0)==A::accepted,"active before rotation");
        if(scenario==2)check(c.revoke(1,true),"idle revoke");
        else check(c.install({2,key,fresh_epoch,id,L::http,1,10,true,true},1,true),"replace listener credential");
        if(scenario==1){
            check(client.write(frame(sign({t,ApiOperation::stop,m.view().generation,5},2,fresh_epoch))),"replacement request");
            check(listener.step(0)==X::closed_without_reply&&client.closed_without_data(),"active retirement");
        }else{
            // The queued connection must not enter the replacement authority.
            check(listener.accept_once(t,5,0)==A::retired&&client.closed_without_data(),"queued retirement");
        }
        check(!listener.port()&&!listener.open(9,0)&&!m.view().stop_asserted(),"permanent closure without STOP");
    }
    {NetworkStatusOwner n(20);ApiCredentialOwner c;thm::MockModes m(7);
     check(n.submit({id,1,0,LinkPhase::addressed},0),"address only");
     LoopbackListener listener(n.port(),c.port(),{},m,5);
     check(!listener.open(9,0)&&!listener.port(),"missing credential forbids listener");}
    {NetworkStatusOwner n(20);ApiCredentialOwner c;thm::MockModes m(7);
     check(n.submit({id,1,0,LinkPhase::addressed},0)&&c.install({1,key,epoch,id,L::http,1,5,true,true},0,true),"short credential");
     LoopbackListener listener(n.port(),c.port(),{},m,5);
     check(!listener.open(6,0)&&!listener.port(),"listener cannot outlive credential");}
    {NetworkStatusOwner n(20);ApiCredentialOwner c;thm::MockModes m(7);
     check(n.submit({id,1,0,LinkPhase::addressed},0)&&c.install({1,key,epoch,id,L::http,1,5,true,true},0,true),"equal credential");
     LoopbackListener listener(n.port(),c.port(),{},m,5);
     check(listener.open(5,0),"equal expiry allowed");
     check(listener.accept_once({L::http,id,2,1},4,0)==A::rejected,"wrong credential session");
     check(listener.step(5)==X::closed_without_reply&&!listener.port(),"credential boundary closes");}
}
void response_parser(){
    using thm::qualification::decode_unverified_http_reply;
    using thm::qualification::ClaimedReply;
    constexpr std::string_view header="HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: ";
    std::string wire(header);wire+="28\r\n\r\n";
    const auto offset=wire.size();
    std::array<char,28> body{};body[0]=2;body[1]=1;body[2]=3;body[3]=5;
    body[4]=1;body[19]=4;body[27]=9;
    wire.append(body.data(),body.size());
    auto parse=[](std::string_view s,ApiOperation op=ApiOperation::status,bool eof=true){
        return decode_unverified_http_reply({reinterpret_cast<std::uint8_t const*>(s.data()),s.size()},op,eof);
    };
    auto out=parse(wire);
    check(out&&out->claim==ClaimedReply::status&&out->generation==(std::uint64_t{1}<<56)&&out->captured_at==4&&out->expiry==9,"big-endian fields");
    check(!parse(wire,ApiOperation::status,false)&&!parse(wire,ApiOperation::stop),"EOF and operation required");
    for(std::size_t i=0;i<wire.size();++i)check(!parse(std::string_view(wire).substr(0,i)),"truncated response");
    for(std::size_t i=0;i<offset;++i){auto bad=wire;bad[i]^=1;check(!parse(bad),"header mutation");}
    check(!parse(wire+"x")&&!parse(std::string(193,'x')),"trailing and oversized");
    for(unsigned i=0;i<256;++i){
        auto bad=wire;bad[offset+3]=static_cast<char>(i);
        check(parse(bad).has_value()==(i==5),"active flags");
        bad=wire;bad[offset+2]=static_cast<char>(i);
        check(parse(bad).has_value()==(i>=1&&i<=4),"intent range");
    }
    auto bad=wire;bad[offset]=3;check(!parse(bad),"version");
    bad=wire;bad[offset+1]=2;check(!parse(bad),"outcome");
    bad=wire;bad[offset+4]=0;check(!parse(bad),"zero generation");
    bad=wire;bad[offset+27]=4;check(!parse(bad),"expiry equals capture");
    bad=wire;bad[offset+27]=3;check(!parse(bad),"expiry before capture");
    bad=wire;bad[offset+2]=0;bad[offset+3]=0;bad[offset+27]=0;check(parse(bad).has_value(),"stopped");
    bad[offset+3]=3;check(!parse(bad),"contradictory stopped");
    bad[offset+3]=4;check(!parse(bad),"stopped expiry flag");
    std::string stop(header);stop+="2\r\n\r\n";stop.push_back(2);stop.push_back(2);
    check(parse(stop,ApiOperation::stop).has_value()&&!parse(stop)&&!parse(stop,ApiOperation::stop,false),"STOP syntax only");
    check(!parse(stop+"x",ApiOperation::stop),"STOP trailing");
    thm::qualification::CandidateHttpResponse direct{};
    ApiReply stopped{ApiOutcome::stop_applied_mock,{}};
    auto wrapped=thm::qualification::encode_candidate_http_reply(stopped,0);
    check(thm::qualification::write_candidate_http_reply(direct,stopped,0)&&wrapped&&
          direct.bytes==wrapped->bytes&&direct.size==wrapped->size&&
          std::string_view(reinterpret_cast<char const*>(direct.bytes.data()),direct.size)==stop,
          "direct STOP response equals independent wire and wrapper");
    check(!thm::qualification::write_candidate_http_reply(direct,{},0)&&direct.size==0&&
          direct.bytes==thm::qualification::CandidateHttpResponse{}.bytes,
          "refused direct response clears output");
    thm::MockModes modes(7);thm::ModeEvidence evidence{0,7,true,true};
    auto ready=modes.observe(evidence);
    check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},evidence)==thm::ModeResult::admitted_mock,
          "direct status fixture");
    ApiReply status{ApiOutcome::status_available,ModeStatusSnapshot{modes.view(),0}};
    wrapped=thm::qualification::encode_candidate_http_reply(status,0);
    check(thm::qualification::write_candidate_http_reply(direct,status,0)&&wrapped&&
          direct.bytes==wrapped->bytes&&direct.size==wrapped->size&&
          decode_unverified_http_reply(std::span(direct.bytes).first(direct.size),ApiOperation::status,true).has_value(),
          "direct status response parity");
    check(!thm::qualification::write_candidate_http_reply(direct,status,9)&&direct.size==0&&
          direct.bytes==thm::qualification::CandidateHttpResponse{}.bytes,"expired response clears output");
}
void signed_reply_tests(){
    using namespace thm::qualification;
    static_assert(!std::is_default_constructible_v<VerifiedReplyClaim>);
    static_assert(!std::is_constructible_v<VerifiedReplyClaim,UnverifiedHttpReply>);
    static_assert(!std::is_copy_constructible_v<SignedReplyVerifier>);
    // Distinct public RFC8032 test vector 2 key; no real server secret.
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey server_key{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr ReplyChallenge nonce{1,2,3,4};
    auto request=sign({{L::http,{1,1},1,1},ApiOperation::status,0,5});
    constexpr std::string_view header="HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: ";
    std::string wire(header);wire+="28\r\n\r\n";
    std::array<char,28> body{};body[0]=2;body[1]=1;body[2]=3;body[3]=5;body[11]=3;body[27]=9;
    wire.append(body.data(),body.size());
    auto bytes=[](std::string_view s){return std::span<std::uint8_t const>(reinterpret_cast<std::uint8_t const*>(s.data()),s.size());};
    auto signer=[&](std::span<std::uint8_t const> message){
        std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)> k(EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519,nullptr,server_seed.data(),server_seed.size()),EVP_PKEY_free);
        std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
        AuthSignature sig{};std::size_t size=sig.size();
        if(!k||!ctx||EVP_DigestSignInit(ctx.get(),nullptr,nullptr,nullptr,k.get())!=1||
           EVP_DigestSign(ctx.get(),sig.data(),&size,message.data(),message.size())!=1||size!=sig.size())::thm::qualification::test_diagnostic::abort_at();
        return sig;
    };
    // Independently assemble the protocol transcript in the test, not via production encoder.
    std::string expected="THERMION-REPLY-V1";
    auto append=[&](auto const& arr){expected.append(reinterpret_cast<char const*>(arr.data()),arr.size());};
    append(server_key);append(encode_auth(request));append(request.signature);append(nonce);
    expected.push_back(static_cast<char>(wire.size()>>8));expected.push_back(static_cast<char>(wire.size()));expected+=wire;
    auto transcript=encode_reply_transcript(server_key,request,nonce,bytes(wire));
    check(transcript&&transcript->size==expected.size()&&
          std::string_view(reinterpret_cast<char const*>(transcript->bytes.data()),transcript->size)==expected,"canonical signed response transcript");
    ReplyTranscript direct{};
    direct.bytes.fill(0xa5);direct.size=direct.bytes.size();
    check(write_reply_transcript(direct,server_key,request,nonce,bytes(wire))&&
          transcript&&direct.size==transcript->size&&direct.bytes==transcript->bytes,
          "caller-owned transcript matches independent canonical wrapper");
    check(!write_reply_transcript(direct,server_key,request,{},bytes(wire))&&
          direct.size==0&&direct.bytes==ReplyTranscript{}.bytes,
          "invalid transcript clears previous output");
    std::array<std::uint8_t,192> maximum{};maximum.fill(0x5a);
    check(write_reply_transcript(direct,server_key,request,nonce,maximum)&&
          direct.size==direct.bytes.size()&&direct.bytes.back()==0x5a,
          "maximum transcript uses exact capacity");
    std::array<std::uint8_t,193> oversized{};
    check(!write_reply_transcript(direct,server_key,request,nonce,oversized)&&
          direct.size==0&&direct.bytes==ReplyTranscript{}.bytes,
          "oversized transcript rejected and cleared");
    auto sig=signer(bytes(expected));
    {SignedReplyVerifier verifier(server_key,request,nonce,20,10);
     auto out=verifier.finish(bytes(wire),sig,true,11);
     check(out&&out->claim().claim==ClaimedReply::status&&out->claim().generation==3,"pinned server valid response");
     check(!verifier.finish(bytes(wire),sig,true,11),"response consumed");}
    auto reject=[&](AuthKey const& pin,SignedApiProof const& req,ReplyChallenge const& challenge,
        std::string_view response,AuthSignature const& signature,bool eof=true,std::optional<NetworkTick> now=11){
        SignedReplyVerifier verifier(pin,req,challenge,20,10);
        return !verifier.finish(bytes(response),signature,eof,now)&&!verifier.finish(bytes(wire),sig,true,11);
    };
    for(std::size_t i=0;i<sig.size();++i){auto bad=sig;bad[i]^=1;check(reject(server_key,request,nonce,wire,bad),"server signature mutation");}
    for(std::size_t i=0;i<wire.size();++i){auto bad=wire;bad[i]^=1;check(reject(server_key,request,nonce,bad,sig),"signed response mutation");}
    for(std::size_t i=0;i<nonce.size();++i){auto bad=nonce;bad[i]^=1;check(reject(server_key,request,bad,wire,sig),"challenge mutation");}
    for(std::size_t i=0;i<request.signature.size();++i){auto bad=request;bad.signature[i]^=1;check(reject(server_key,bad,nonce,wire,sig),"request signature mutation");}
    auto changed=request;++changed.request.token.operation;
    check(reject(server_key,changed,nonce,wire,sig),"wrong operation token");
    changed=request;++changed.generation;check(reject(server_key,changed,nonce,wire,sig),"wrong generation");
    changed=request;changed.epoch[0]^=1;check(reject(server_key,changed,nonce,wire,sig),"wrong epoch");
    changed=request;changed.request.expiry++;check(reject(server_key,changed,nonce,wire,sig),"wrong request expiry");
    check(reject(key,request,nonce,wire,sig),"client key is not server pin");
    check(reject({},request,nonce,wire,sig)&&reject(server_key,request,{},wire,sig),"empty pin or challenge");
    check(reject(server_key,request,nonce,wire,sig,false),"no EOF");
    check(reject(server_key,request,nonce,wire,sig,true,20)&&reject(server_key,request,nonce,wire,sig,true,9)&&
          reject(server_key,request,nonce,wire,sig,true,std::nullopt),"local clock and deadline");
    auto forged=wire;forged.back()=10;
    check(decode_unverified_http_reply(bytes(forged),ApiOperation::status,true).has_value()&&
          reject(server_key,request,nonce,forged,sig),"syntactic response is not authentic");
    // Even a valid server signature cannot admit a malformed response.
    auto malformed=wire+"x";auto bad_transcript=encode_reply_transcript(server_key,request,nonce,bytes(malformed));
    if(!bad_transcript)::thm::qualification::test_diagnostic::abort_at();
    auto bad_sig=signer(std::span(bad_transcript->bytes).first(bad_transcript->size));
    check(reject(server_key,request,nonce,malformed,bad_sig),"signed malformed response denied");
    auto stop_request=sign({{L::http,{1,1},1,2},ApiOperation::stop,3,5});
    std::string stop(header);stop+="2\r\n\r\n";stop.push_back(2);stop.push_back(2);
    auto stop_message=encode_reply_transcript(server_key,stop_request,nonce,bytes(stop));
    if(!stop_message)::thm::qualification::test_diagnostic::abort_at();
    auto stop_signature=signer(std::span(stop_message->bytes).first(stop_message->size));
    {SignedReplyVerifier verifier(server_key,stop_request,nonce,20,10);
     auto reply=verifier.finish(bytes(stop),stop_signature,true,11);
     check(reply&&reply->claim().claim==ClaimedReply::mock_stop,"signed mock STOP claim only");}
    check(reject(server_key,request,nonce,stop,stop_signature),"STOP cannot satisfy status");
    {SignedReplyVerifier verifier(server_key,request,nonce,10,10);
     check(!verifier.finish(bytes(wire),sig,true,10),"invalid initial deadline");}
    {SignedReplyVerifier verifier(server_key,request,nonce,20,std::nullopt);
     check(!verifier.finish(bytes(wire),sig,true,11),"missing initial clock");}
    for(std::size_t i=0;i<server_key.size();++i){auto bad=server_key;bad[i]^=1;check(reject(bad,request,nonce,wire,sig),"pinned server key mutation");}
}
template<class T> concept HasPublicTypedDispatch=requires(T const& x,thm::candidate::ApiRequest request){
    x.dispatch(request,std::optional<thm::candidate::NetworkTick>{0});
};
static_assert(!HasPublicTypedDispatch<thm::candidate::NativeApiIngress>);
static_assert(!HasPublicTypedDispatch<thm::candidate::SignedApiIngress>);
template<class T> concept HasPublicSnapshotHandler=requires(T& x,thm::candidate::SignedApiProof const& proof,
    thm::qualification::ReplyChallenge const& challenge){
    x.handle_snapshot(proof,challenge,std::optional<thm::candidate::NetworkTick>{0});
};
static_assert(!HasPublicSnapshotHandler<thm::qualification::SignedReplyServer>);
void signed_server_tests(){
    using namespace thm::qualification;
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey server_pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr NetworkIdentity id{1,1};
    constexpr ReplyChallenge nonce{1,2,3,4};
    NetworkStatusOwner wifi(20);ApiCredentialOwner store;thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&store.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"server setup");
    thm::ModeEvidence ev{0,7,true,true};auto ready=modes.observe(ev);
    check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==thm::ModeResult::admitted_mock&&status.capture(ev),"server mode");
    {SignedReplyServer invalid(wifi.port(),store.port(),status.port(),modes,5,{});
     check(!invalid.public_key(),"zero seed refused");}
    {SignedReplyServer invalid(wifi.port(),store.port(),status.port(),modes,5,seed);
     check(!invalid.public_key(),"client key reuse refused");}
    SignedReplyServer server(wifi.port(),store.port(),status.port(),modes,5,server_seed);
    check(server.public_key()==server_pin,"derived public key matches independent pin");
    {
        auto supplied=server_seed;
        struct MutatingSeed {CredentialPort source;AuthKey* input;AuthKey replacement;};
        MutatingSeed context{store.port(),&supplied,{}};
        CredentialPort port{&context,[](void const* p) noexcept -> std::optional<ApiCredential>{
            auto const& x=*static_cast<MutatingSeed const*>(p);
            *x.input=x.replacement;return x.source.current();
        }};
        SignedReplyServer original(wifi.port(),port,status.port(),modes,5,supplied);
        check(!nonzero_auth_bytes(supplied)&&original.public_key()==server_pin,"server seed captured before provider");
        auto proof=sign({{L::http,id,1,1},ApiOperation::status,0,5});
        auto reply=original.handle(proof,nonce,0);
        check(reply.has_value(),"server snapshot signs actual response");
        if(reply){
            SignedReplyVerifier verify(server_pin,proof,nonce,20,10);
            check(verify.finish(std::span(reply->response.bytes).first(reply->response.size),reply->signature,true,11).has_value(),"server snapshot verifies against original pin");
        }
        context.replacement=server_seed;
        SignedReplyServer invalid(wifi.port(),port,status.port(),modes,5,supplied);
        check(supplied==server_seed&&!invalid.public_key(),"provider cannot replace initially invalid server seed");
    }
    SessionToken t{L::http,id,1,1};
    auto proof=sign({t,ApiOperation::status,0,5});
    auto response=server.handle(proof,nonce,0);
    check(response.has_value(),"actual signed API status signed by server");
    if(response){
        auto bytes=std::span(response->response.bytes).first(response->response.size);
        SignedReplyVerifier verifier(server_pin,proof,nonce,20,10);
        auto claim=verifier.finish(bytes,response->signature,true,11);
        check(claim&&claim->claim().claim==ClaimedReply::status&&claim->claim().intent==3,"client verifies actual server output");
        auto transcript=encode_reply_transcript(server_pin,proof,nonce,bytes);
        if(!transcript)::thm::qualification::test_diagnostic::abort_at();
        std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)> k(EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519,nullptr,server_pin.data(),server_pin.size()),EVP_PKEY_free);
        std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
        check(k&&ctx&&EVP_DigestVerifyInit(ctx.get(),nullptr,nullptr,nullptr,k.get())==1&&
              EVP_DigestVerify(ctx.get(),response->signature.data(),response->signature.size(),transcript->bytes.data(),transcript->size)==1,"independent OpenSSL verifies server signature");
    }
    check(!server.handle(proof,nonce,0),"same operation cannot sign twice");
    // A valid status with a different operation must not reuse the old
    // staged token or old signature, and remains independently verifiable.
    ++t.operation;proof=sign({t,ApiOperation::status,0,5});
    auto second_status=server.handle(proof,nonce,0);
    check(second_status.has_value(),"fresh staged token and body after consumed status");
    if(second_status){
        SignedReplyVerifier verifier(server_pin,proof,nonce,20,10);
        check(verifier.finish(std::span(second_status->response.bytes).first(second_status->response.size),
              second_status->signature,true,11).has_value(),"fresh staged proof verifies");
    }
    ++t.operation;proof=sign({t,ApiOperation::stop,modes.view().generation,5});
    auto malformed_proof=proof;malformed_proof.generation=0;
    check(!server.handle(malformed_proof,nonce,0)&&!modes.view().stop_asserted()&&server.public_key()==server_pin,
          "invalid staged proof never dispatched");
    check(!server.handle(proof,nonce,0),"invalid staged operation remains consumed");
    ++t.operation;proof=sign({t,ApiOperation::status,0,5});
    auto after_invalid=server.handle(proof,nonce,0);
    check(after_invalid.has_value(),"invalid stage cleared before next valid operation");
    if(after_invalid){
        SignedReplyVerifier verifier(server_pin,proof,nonce,20,10);
        check(verifier.finish(std::span(after_invalid->response.bytes).first(after_invalid->response.size),
              after_invalid->signature,true,11).has_value(),"next response binds only its own snapshot");
    }
    ++t.operation;proof=sign({t,ApiOperation::stop,modes.view().generation,5});auto bad=proof;bad.signature[0]^=1;
    check(!server.handle(bad,nonce,0)&&!modes.view().stop_asserted(),"bad request cannot sign or STOP");
    check(!server.handle(proof,nonce,0),"failed operation consumed");
    ++t.operation;proof=sign({t,ApiOperation::stop,modes.view().generation,5});
    check(!server.handle(proof,{},0)&&!modes.view().stop_asserted(),"empty challenge denies dispatch");
    ++t.operation;proof=sign({t,ApiOperation::stop,modes.view().generation,5});
    response=server.handle(proof,nonce,0);
    check(response&&modes.view().stop_asserted(),"actual mock STOP signed");
    if(response){SignedReplyVerifier verifier(server_pin,proof,nonce,20,10);
        auto claim=verifier.finish(std::span(response->response.bytes).first(response->response.size),response->signature,true,11);
        check(claim&&claim->claim().claim==ClaimedReply::mock_stop,"verified mock STOP claim");}
    ++t.operation;auto fresh=epoch;fresh[0]=4;
    check(store.install({2,key,fresh,id,L::http,1,10,true,true},1,true),"rotate server credential");
    proof=sign({t,ApiOperation::status,0,5},2,fresh);
    check(!server.handle(proof,nonce,0)&&!server.public_key(),"credential rotation retires signer");
    {SignedReplyServer other(wifi.port(),store.port(),status.port(),modes,5,server_seed);
     check(other.public_key()==server_pin&& !other.handle(proof,nonce,std::nullopt)&&!other.public_key(),"missing clock retires key");}
    // A provider callback may mutate its own caller's request storage.
    // Signing must remain bound to the snapshot actually authenticated.
    {NetworkStatusOwner n(20);ApiCredentialOwner c;thm::MockModes m(7);ApiModeStatusOwner s(m,3);
     check(n.submit({id,1,0,LinkPhase::addressed},0)&&c.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"snapshot setup");
     (void)m.observe(ev);check(s.capture(ev),"snapshot status");
     auto original=sign({{L::http,id,1,1},ApiOperation::status,0,5});
     auto mutable_proof=original;auto mutable_nonce=nonce;
     auto nested=sign({{L::http,id,1,2},ApiOperation::status,0,5});
     struct Context {
         ApiModeStatusOwner& status;
         SignedApiProof& proof;
         ReplyChallenge& nonce;
         SignedApiProof nested;
         ReplyChallenge nested_nonce;
         SignedReplyServer* server{};
         bool attempted{},denied{};
     };
     Context ctx{s,mutable_proof,mutable_nonce,nested,nonce};
     ApiStatusPort port{&ctx,[](void* p,std::optional<NetworkTick> now) noexcept{
         auto& x=*static_cast<Context*>(p);++x.proof.request.token.operation;x.nonce[0]^=1;
         if(x.server&&!x.attempted){
             x.attempted=true;
             x.denied=!x.server->handle(x.nested,x.nested_nonce,now)&&!x.server->tick(now);
         }
         return x.status.port().current(now);
     }};
     SignedReplyServer isolated(n.port(),c.port(),port,m,5,server_seed);
     ctx.server=&isolated;
     auto reply=isolated.handle(mutable_proof,mutable_nonce,0);
     check(reply&&mutable_proof.request!=original.request&&mutable_nonce!=nonce,"callback mutation observed");
     check(ctx.attempted&&ctx.denied,"status provider cannot reenter signer or consume nested operation");
     if(reply){
         auto data=std::span(reply->response.bytes).first(reply->response.size);
         SignedReplyVerifier good(server_pin,original,nonce,20,10),wrong(server_pin,mutable_proof,mutable_nonce,20,10);
         check(good.finish(data,reply->signature,true,11).has_value()&&!wrong.finish(data,reply->signature,true,11),"signed snapshot not mutable caller storage");
     }
     auto subsequent=isolated.handle(nested,nonce,0);
     check(subsequent.has_value(),"reentrant refusal preserves next operation");
     if(subsequent){
         SignedReplyVerifier verify(server_pin,nested,nonce,20,10);
         check(verify.finish(std::span(subsequent->response.bytes).first(subsequent->response.size),
               subsequent->signature,true,11).has_value(),"next operation verified after callback reentry");
     }}
}
void challenge_wire_tests(){
    using namespace thm::qualification;
    // The envelope encoder is structural only: exercise all payload
    // lengths and independently check every wire byte and unused tail.
    {
        std::array<std::uint8_t,193> body{};
        AuthSignature signature{};
        for(std::size_t i=0;i<body.size();++i)body[i]=static_cast<std::uint8_t>((i*17U+9U)&255U);
        for(std::size_t i=0;i<signature.size();++i)signature[i]=static_cast<std::uint8_t>((i*13U+5U)&255U);
        for(std::size_t n=1;n<=192;++n){
            auto encoded=encode_challenge_reply(std::span(body).first(n),signature);
            ChallengeReplyBytes expected{};
            expected.bytes[0]=1;
            expected.bytes[1]=0;
            expected.bytes[2]=static_cast<std::uint8_t>(n);
            std::copy_n(body.begin(),n,expected.bytes.begin()+3);
            std::copy(signature.begin(),signature.end(),expected.bytes.begin()+3+n);
            expected.size=3+n+signature.size();
            check(encoded&&encoded->size==expected.size&&encoded->bytes==expected.bytes,
                  "challenge reply exact envelope and zero tail");
        }
        check(!encode_challenge_reply({},signature),"challenge reply empty payload refused");
        check(!encode_challenge_reply(body,signature),"challenge reply oversized payload refused");
    }
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr NetworkIdentity id{1,1};
    SessionToken t{L::http,id,1,1};
    ReplyChallenge nonce{8,9,10};
    NetworkStatusOwner wifi(20);ApiCredentialOwner store;thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&store.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"wire setup");
    thm::ModeEvidence ev{0,7,true,true};auto ready=modes.observe(ev);
    check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==thm::ModeResult::admitted_mock&&status.capture(ev),"wire mode");
    SignedReplyServer server(wifi.port(),store.port(),status.port(),modes,5,server_seed);
    auto make=[&](SignedApiProof proof,AuthKey const& server_pin){
        // independent assembly and OpenSSL client signature
        std::string message="THERMION-CHALLENGE-V1";
        auto append=[&](auto const& arr){message.append(reinterpret_cast<char const*>(arr.data()),arr.size());};
        append(server_pin);append(encode_auth(proof));append(proof.signature);append(nonce);
        auto actual=challenge_auth(server_pin,proof,nonce);
        check(std::string_view(reinterpret_cast<char const*>(actual.data()),actual.size())==message,"challenge canonical binding");
        ChallengeRequest r{proof,nonce,{}};
        std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)> k(EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519,nullptr,seed.data(),seed.size()),EVP_PKEY_free);
        std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
        std::size_t size=r.binding.size();
        if(!k||!ctx||EVP_DigestSignInit(ctx.get(),nullptr,nullptr,nullptr,k.get())!=1||
           EVP_DigestSign(ctx.get(),r.binding.data(),&size,reinterpret_cast<unsigned char const*>(message.data()),message.size())!=1||size!=r.binding.size())::thm::qualification::test_diagnostic::abort_at();
        auto wire=encode_challenge_request(r);if(!wire)::thm::qualification::test_diagnostic::abort_at();return *wire;
    };
    auto proof=sign({t,ApiOperation::status,0,5});auto request=make(proof,pin);
    {
        auto body=encode_web_ui_proof(proof);if(!body)::thm::qualification::test_diagnostic::abort_at();
        std::array<std::uint8_t,api_wire_body_size> direct{};
        check(write_web_ui_proof(direct,proof)&&std::equal(direct.begin(),direct.end(),body->bytes.begin())&&
              std::equal(direct.begin(),direct.end(),request.begin()+1),"direct signed body byte parity");
        auto decoded=decode_signed_api(t,direct);
        check(decoded&&encode_auth(*decoded)==encode_auth(proof)&&decoded->signature==proof.signature,"direct signed body decode parity");
        for(std::size_t i=0;i<direct.size();++i)
            check(!decode_signed_api(t,std::span(direct).first(i)),"direct signed body truncation");
        auto original=direct;
        check(!write_web_ui_proof(std::span(direct).first(direct.size()-1),proof)&&direct==original,
              "wrong output extent leaves body unchanged");
        auto invalid=proof;invalid.generation=0;
        check(!write_web_ui_proof(direct,invalid)&&direct==original,"invalid proof leaves body unchanged");
        std::array<std::uint8_t,api_wire_body_size+1> oversized{};
        check(!decode_signed_api(t,oversized)&&!write_web_ui_proof(oversized,proof),"oversized signed body denied");
    }
    for(std::size_t i=0;i<request.size();++i){
        check(!server.handle_wire(t,std::span(request).first(i),true,0),"request truncation");
        auto bad=request;bad[i]^=1;
        check(!server.handle_wire(t,bad,true,0),"request byte mutation");
    }
    check(!server.handle_wire(t,request,false,0),"request EOF mandatory");
    auto wrong=t;++wrong.operation;check(!server.handle_wire(wrong,request,true,0),"external token bound");
    check(!server.handle_wire(t,make(proof,key),true,0),"wrong server pin binding");
    check(server.tick(0)&&server.tick(0)&&server.public_key()==pin,"idle ticks leave operation available");
    auto reply=server.handle_wire(t,request,true,0);check(reply.has_value(),"wire status");
    if(reply){
        auto bytes=std::span(reply->bytes).first(reply->size);
        SignedReplyVerifier verifier(pin,proof,nonce,20,10);
        auto claim=finish_challenge_reply(verifier,bytes,true,11);
        check(claim&&claim->claim().claim==ClaimedReply::status,"wire verified status");
        for(std::size_t i=0;i<bytes.size();++i){
            SignedReplyVerifier v(pin,proof,nonce,20,10);
            auto bad=reply->bytes;bad[i]^=1;
            check(!finish_challenge_reply(v,std::span(bad).first(reply->size),true,11)&&!finish_challenge_reply(v,bytes,true,11),"response mutation consumes verifier");
            SignedReplyVerifier truncated(pin,proof,nonce,20,10);
            check(!finish_challenge_reply(truncated,bytes.first(i),true,11),"reply truncation");
        }
        SignedReplyVerifier no_eof(pin,proof,nonce,20,10);
        check(!finish_challenge_reply(no_eof,bytes,false,11)&&!finish_challenge_reply(no_eof,bytes,true,11),"reply EOF and consumption");
    }
    check(!server.handle_wire(t,request,true,0),"wire replay");
    ++t.operation;nonce[0]=11;proof=sign({t,ApiOperation::stop,modes.view().generation,5});request=make(proof,pin);
    auto changed=request;changed[123]^=1;
    check(!server.handle_wire(t,changed,true,0)&&!modes.view().stop_asserted(),"challenge tamper cannot dispatch STOP");
    reply=server.handle_wire(t,request,true,0);
    check(reply&&modes.view().stop_asserted(),"wire mock STOP");
    if(reply){SignedReplyVerifier v(pin,proof,nonce,20,10);
        auto claim=finish_challenge_reply(v,std::span(reply->bytes).first(reply->size),true,11);
        check(claim&&claim->claim().claim==ClaimedReply::mock_stop,"wire verified mock STOP");}
    check(!server.handle_wire(t,{},true,2)&&server.public_key()==pin,"malformed frame observes time");
    check(!server.handle_wire(t,{},true,1)&&!server.public_key(),"malformed clock regression retires");
    {SignedReplyServer other(wifi.port(),store.port(),status.port(),modes,5,server_seed);
     check(other.public_key()==pin&&store.revoke(1,true),"wire revoke setup");
     check(!other.handle_wire(t,{},true,0)&&!other.public_key(),"malformed frame observes revocation");}
}
void client_lifecycle(){
    using namespace thm::qualification;
    std::printf("THERMION_CLIENT_OWNER_BYTES %zu previous_layout %zu\n",
        sizeof(ChallengeClient),sizeof(layout_evidence::PreviousChallengeClientLayout));
    std::printf("THERMION_SIGNED_INGRESS_BYTES %zu previous_layout %zu\n",
        sizeof(SignedApiIngress),sizeof(layout_evidence::PreviousSignedIngressLayout));
    std::printf("THERMION_SIGNED_SERVER_BYTES %zu previous_layout %zu compact_layout %zu\n",
        sizeof(SignedReplyServer),sizeof(layout_evidence::PreviousSignedServerLayout),
        sizeof(layout_evidence::PreviousCompactServerLayout));
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr NetworkIdentity id{1,1};
    SessionToken t{L::http,id,1,1};
    NetworkStatusOwner wifi(20);ApiCredentialOwner store;thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&store.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"client setup");
    thm::ModeEvidence ev{0,7,true,true};auto ready=modes.observe(ev);
    check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==thm::ModeResult::admitted_mock&&status.capture(ev),"client mode");
    struct Entropy {unsigned calls{};bool fail{},zero{},repeat{};ChallengeClient* client{};bool nested_denied{};};
    Entropy entropy;
    ChallengeEntropyPort source{&entropy,[](void* p,ChallengeEntropy& out) noexcept{
        auto& e=*static_cast<Entropy*>(p);++e.calls;
        if(e.client)e.nested_denied=!e.client->cancel(100)&&!e.client->begin({},110,100)&&!e.client->finish({},true,100);
        if(e.fail)return false;
        if(!e.zero)out.fill(e.repeat?std::uint8_t{0x42}:static_cast<std::uint8_t>(e.calls)); // deterministic fixture, not real entropy
        return true;
    }};
    SignedReplyServer server(wifi.port(),store.port(),status.port(),modes,5,server_seed);
    ChallengeClient client(store.port(),pin,seed,source);entropy.client=&client;
    auto req=[&](ApiOperation op=ApiOperation::status){return ApiRequest{t,op,op==ApiOperation::stop?modes.view().generation:0,5};};
    // A credential callback can alias and change the caller's provisioning
    // arguments. The construction-time pin and seed must remain authoritative.
    {
        auto supplied_pin=pin;auto supplied_seed=seed;
        struct MutatingCredential {
            CredentialPort source;AuthKey* pin;AuthKey* seed;unsigned calls{};
        } mutation{store.port(),&supplied_pin,&supplied_seed};
        CredentialPort port{&mutation,[](void const* p) noexcept -> std::optional<ApiCredential>{
            auto& x=*static_cast<MutatingCredential const*>(p);
            *x.pin=key;x.seed->fill(0);
            return x.source.current();
        }};
        Entropy probe_entropy;auto probe_source=source;probe_source.context=&probe_entropy;
        SignedReplyServer probe_server(wifi.port(),store.port(),status.port(),modes,5,server_seed);
        ChallengeClient probe(port,supplied_pin,supplied_seed,probe_source);
        check(supplied_pin==key&&!nonzero_auth_bytes(supplied_seed),"provider changed caller provisioning inputs");
        auto wire=probe.begin(req(),110,100);
        check(wire.has_value(),"client uses original provisioning input snapshot");
        if(wire){
            auto reply=probe_server.handle_wire(t,*wire,true,0);
            check(reply.has_value(),"original pin binding accepted by original server");
            if(reply){
                auto claim=probe.finish(std::span(reply->bytes).first(reply->size),true,101);
                check(claim&&claim->claim().claim==ClaimedReply::status,"original pin verifies signed response");
            }
        }
    }
    // Provider callbacks are allowed to modify their own caller-owned
    // buffers during synchronous reads. Both protocol directions must
    // authenticate the exact pre-callback snapshot, never the later bytes.
    {
        struct RequestMutation {
            NetworkStatusPort source;
            ChallengeRequestBytes* target{};
            ChallengeRequestBytes replacement{};
            unsigned changes{};
        } request_mutation{wifi.port()};
        NetworkStatusPort network{&request_mutation,[](void* p,std::optional<NetworkTick> now) noexcept{
            auto& x=*static_cast<RequestMutation*>(p);
            if(x.target){
                *x.target=x.replacement;
                x.target=nullptr;++x.changes;
            }
            return x.source.current(now);
        }};
        struct ReplyMutation {
            CredentialPort source;
            ChallengeReplyBytes* target{};
            ChallengeReplyBytes replacement{};
            unsigned changes{};
        } reply_mutation{store.port()};
        CredentialPort credentials{&reply_mutation,[](void const* p) noexcept{
            auto& x=*const_cast<ReplyMutation*>(static_cast<ReplyMutation const*>(p));
            if(x.target){
                *x.target=x.replacement;
                x.target=nullptr;++x.changes;
            }
            return x.source.current();
        }};
        Entropy snapshot_entropy;auto snapshot_source=source;snapshot_source.context=&snapshot_entropy;
        SignedReplyServer snapshot_server(network,store.port(),status.port(),modes,5,server_seed);
        ChallengeClient snapshot_client(credentials,pin,seed,snapshot_source);
        auto snapshot_token=t;
        for(unsigned attempt=0;attempt<2;++attempt){
            snapshot_token.operation=1+attempt;
            auto wire=snapshot_client.begin({snapshot_token,ApiOperation::status,0,5},110,100+attempt);
            if(!wire)::thm::qualification::test_diagnostic::abort_at();
            auto original=*wire;
            auto corrupted=original;corrupted.back()^=1;
            // First valid->invalid, then invalid->valid, with an independently
            // reserved operation. Mutation of binding cannot change the decision.
            *wire=attempt?corrupted:original;
            request_mutation.target=&*wire;
            request_mutation.replacement=attempt?original:corrupted;
            auto response=snapshot_server.handle_wire(snapshot_token,*wire,true,0);
            check(request_mutation.changes==attempt+1&&*wire==request_mutation.replacement,
                  "network callback changed request backing bytes");
            check(response.has_value()==(attempt==0),"server verifies original wire snapshot");
            if(attempt){
                response=snapshot_server.handle_wire(snapshot_token,original,true,0);
                check(response.has_value(),"failed challenge binding never dispatches or consumes signer operation");
            }
            if(!response)::thm::qualification::test_diagnostic::abort_at();
            auto valid_reply=*response;
            auto bad_reply=valid_reply;bad_reply.bytes[bad_reply.size-1]^=1;
            *response=attempt?bad_reply:valid_reply;
            reply_mutation.target=&*response;
            reply_mutation.replacement=attempt?valid_reply:bad_reply;
            auto result=snapshot_client.finish(std::span(response->bytes).first(response->size),true,101);
            check(reply_mutation.changes==attempt+1&&response->bytes==reply_mutation.replacement.bytes,
                  "credential callback changed response backing bytes");
            check(result.has_value()==(attempt==0),"client verifies original response snapshot");
            check(!snapshot_client.finish(std::span(valid_reply.bytes).first(valid_reply.size),true,101),
                  "snapshot verification attempt consumes reservation");
        }
    }
    auto first=client.begin(req(),110,100);
    check(first&&entropy.calls==1&&entropy.nested_denied,"first reservation and reentry");
    check(!client.begin(req(),110,100)&&entropy.calls==1,"one outstanding");
    if(!first)::thm::qualification::test_diagnostic::abort_at();
    auto first_decoded=decode_challenge_request(t,*first,true);
    check(first_decoded&&first_decoded->proof.signature==sign(req()).signature,"request independent OpenSSL signature");
    auto reply=server.handle_wire(t,*first,true,0);
    check(reply.has_value(),"actual server accepts client envelope");
    if(!reply)::thm::qualification::test_diagnostic::abort_at();
    auto bytes=std::span(reply->bytes).first(reply->size);
    auto claim=client.finish(bytes,true,101);
    check(claim&&claim->claim().claim==ClaimedReply::status,"actual end-to-end signed status");
    check(!client.finish(bytes,true,101)&&!client.begin(req(),110,101),"consumed operation");
    ++t.operation;
    auto second=client.begin(req(),110,101);
    if(!second)::thm::qualification::test_diagnostic::abort_at();
    auto second_decoded=decode_challenge_request(t,*second,true);
    check(first_decoded&&second_decoded&&first_decoded->challenge!=second_decoded->challenge&&second_decoded->challenge.back()==2,"operation counter and entropy bound");
    check(!client.finish(bytes,true,102)&&!client.begin(req(),110,102),"previous signed reply denied and reservation burned");
    ++t.operation;
    check(client.begin(req(),110,102).has_value()&&client.cancel(102)&&!client.begin(req(),110,102),"cancel burns operation");
    ++t.operation;
    check(client.begin(req(),103,102).has_value()&&client.awaiting(102)&&!client.awaiting(103)&&
          !client.finish(bytes,true,103)&&!client.begin(req(),110,103),"exclusive deadline burns operation");
    ++t.operation;
    constexpr NetworkTick expiry_tick=104;
    check(client.begin(req(),expiry_tick,103).has_value()&&!client.cancel(expiry_tick)&&!client.awaiting(expiry_tick),
          "expired reservation cannot be canceled");
    check(!client.begin(req(),110,expiry_tick),"expiry preserves operation watermark");
    ++t.operation;
    // The expiry fixture has already observed expiry_tick. Never move the
    // healthy client's local clock backwards to the preceding reservation.
    auto stop=client.begin(req(ApiOperation::stop),110,expiry_tick);check(stop.has_value(),"client STOP reservation");
    if(stop){
        auto response=server.handle_wire(t,*stop,true,0);check(response&&modes.view().stop_asserted(),"actual mock STOP");
        if(response){auto result=client.finish(std::span(response->bytes).first(response->size),true,expiry_tick);
            check(result&&result->claim().claim==ClaimedReply::mock_stop,"client verifies mock claim");}
    }
    ++t.operation;
    check(client.begin(req(),110,expiry_tick).has_value(),"before rotation");
    auto next_epoch=epoch;next_epoch[0]=4;
    check(store.install({2,key,next_epoch,id,L::http,1,10,true,true},1,true),"client rotate");
    check(!client.finish(bytes,true,expiry_tick)&&!client.begin(req(),110,expiry_tick),"rotation retires client");
    entropy.client=nullptr;
    {ChallengeClient wrong(store.port(),pin,server_seed,source);check(!wrong.begin(req(),110,104),"wrong private seed");}
    {ChallengeClient same(store.port(),key,seed,source);check(!same.begin(req(),110,104),"server pin separation");}
    {ChallengeClient fail(store.port(),pin,seed,source);entropy.fail=true;
     check(!fail.begin(req(),110,104),"entropy failure");entropy.fail=false;
     ++t.operation;check(!fail.begin(req(),110,104),"entropy failure permanent");}
    {ChallengeClient zero(store.port(),pin,seed,source);entropy.zero=true;
     check(!zero.begin(req(),110,104),"zero entropy");entropy.zero=false;
     ++t.operation;check(!zero.begin(req(),110,104),"zero entropy permanent");}
    {ChallengeClient repeated(store.port(),pin,seed,source);entropy.repeat=true;
     check(repeated.begin(req(),110,104).has_value()&&repeated.cancel(104),"first entropy sample");
     ++t.operation;check(!repeated.begin(req(),110,104),"consecutive repeated entropy retires");
     entropy.repeat=false;++t.operation;check(!repeated.begin(req(),110,104),"repeated entropy permanent");}
    {
        struct Cyclic {unsigned index{};};
        Cyclic cycle;
        ChallengeEntropyPort cycling{&cycle,[](void* p,ChallengeEntropy& out) noexcept{
            auto& x=*static_cast<Cyclic*>(p);
            out.fill(static_cast<std::uint8_t>(1U+(x.index++%4U)));return true;
        }};
        ChallengeClient probe(store.port(),pin,seed,cycling);
        for(unsigned i=0;i<4;++i){
            ++t.operation;check(probe.begin(req(),110,104).has_value()&&probe.cancel(104),"four distinct entropy samples");
        }
        ++t.operation;check(!probe.begin(req(),110,104),"nonconsecutive four-sample cycle retires");
        cycle.index=1;++t.operation;check(!probe.begin(req(),110,104),"cycle detection permanent");
    }
    {
        struct Alias {CredentialPort source;ChallengeEntropy* exposed{};bool mutated{};};
        Alias alias{store.port()};
        CredentialPort port{&alias,[](void const* p) noexcept -> std::optional<ApiCredential>{
            auto& x=*const_cast<Alias*>(static_cast<Alias const*>(p));
            if(x.exposed){x.exposed->fill(0);x.exposed=nullptr;x.mutated=true;}
            return x.source.current();
        }};
        ChallengeEntropyPort provider{&alias,[](void* p,ChallengeEntropy& out) noexcept{
            auto& x=*static_cast<Alias*>(p);out.fill(0x35);x.exposed=&out;return true;
        }};
        ChallengeClient probe(port,pin,seed,provider);
        ++t.operation;auto wire=probe.begin(req(),110,104);
        check(wire.has_value()&&alias.mutated&&!alias.exposed,"credential callback mutated provider buffer");
        if(wire){
            auto decoded=decode_challenge_request(t,*wire,true);
            ChallengeEntropy expected{};expected.fill(0x35);
            bool same=decoded.has_value();
            if(decoded)for(std::size_t i=0;i<expected.size();++i)if(decoded->challenge[i]!=expected[i])same=false;
            check(same,"challenge uses validated entropy snapshot");
        }
        check(probe.cancel(104),"snapshot reservation consumed");
    }
    {ChallengeClient clock(store.port(),pin,seed,source);
     check(clock.begin(req(),110,104).has_value()&&!clock.cancel(103),"clock regression");
     ++t.operation;check(!clock.begin(req(),110,105),"clock regression permanent");}
}
void challenge_client_cutoff_tests(){
    using namespace thm::qualification;
    constexpr AuthKey pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr NetworkIdentity id{1,1};constexpr SessionToken token{L::http,id,1,1};
    for(bool late:{false,true}){
        auto now=platform_monotonic_tick();auto deadline=platform_deadline(now,500000);
        auto expiry=platform_deadline(now,5000000); if(!now||!deadline||!expiry)::thm::qualification::test_diagnostic::abort_at();
        ApiCredentialOwner store;if(!store.install({1,key,epoch,id,L::http,1,*expiry,true,true},0,true))::thm::qualification::test_diagnostic::abort_at();
        struct Lease{NetworkTick deadline;bool late;unsigned reads{};bool elapsed{};} lease{*deadline,late};
        EntropyAuthorityPort authority{&lease,[](void const* p) noexcept -> std::uint64_t{
            auto& x=*const_cast<Lease*>(static_cast<Lease const*>(p));++x.reads;
            if(x.late&&x.reads==2){auto now=platform_monotonic_tick();if(now&&*now<x.deadline)
                std::this_thread::sleep_for(std::chrono::microseconds(x.deadline-*now+10000));}
            auto after=platform_monotonic_tick();x.elapsed=after&&*after>=x.deadline;return 1;
        }};
        PlatformEntropy entropy(authority);
        ChallengeClient client(store.port(),pin,seed,entropy.port());ChallengeTcp tcp(client,ChallengeClock::platform);
        TcpPair pair;int fd=pair.client;pair.client=-1;now=platform_monotonic_tick();
        if(!now||*now>=*deadline)::thm::qualification::test_diagnostic::abort_at();
        bool accepted=tcp.begin_client(OwnedStream(fd),{token,ApiOperation::status,0,*deadline},*deadline,now);
        std::array<std::uint8_t,260> bytes{};std::size_t used=0;bool eof=false;
        timeval timeout{1,0};if(setsockopt(pair.server,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout)))::thm::qualification::test_diagnostic::abort_at();
        while(used<bytes.size()){const auto k=recv(pair.server,bytes.data()+used,bytes.size()-used,0);
            if(k<=0){eof=k==0;break;}used+=static_cast<std::size_t>(k);}
        check(lease.reads==2&&lease.elapsed==late,"actual platform entropy lease remained current across read");
        check(eof&&accepted==!late&&(late?used==0:used>0),"client refuses late signed wire send");
        std::printf("THERMION_CLIENT_CUTOFF late=%d accepted=%d bytes=%zu eof=%d expired=%d lease_reads=%u\n",late,accepted,used,eof,lease.elapsed,lease.reads);
        tcp.cancel(platform_monotonic_tick());
    }
}
// Actual signed loopback reply. Phase 1 delays the pre-read authority
// observation; phase 2 delays the second read in the same owner step
// (the EOF/verification path). The peer sends before the local cutoff.
void challenge_client_reply_cutoff_tests(){
    using namespace thm::qualification;
    using T=ChallengeTcpProgress;
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr NetworkIdentity id{1,1};
    constexpr SessionToken t{L::http,id,1,1};
    for(unsigned phase:{0U,1U,2U}){
        const auto start=platform_monotonic_tick();
        const auto deadline=platform_deadline(start,1000000);
        const auto expiry=platform_deadline(start,5000000);
        if(!start||!deadline||!expiry)::thm::qualification::test_diagnostic::abort_at();
        NetworkStatusOwner wifi(5000000);ApiCredentialOwner store;thm::MockModes modes(7);
        ApiModeStatusOwner status(modes,5000000);
        thm::ModeEvidence ev{*start,7,true,true};(void)modes.observe(ev);
        if(!wifi.submit({id,1,*start,LinkPhase::addressed},start)||
           !store.install({1,key,epoch,id,L::http,1,*expiry,true,true},0,true)||!status.capture(ev))::thm::qualification::test_diagnostic::abort_at();
        struct Probe {CredentialPort source;NetworkTick deadline;unsigned delay_read,reads{};
            bool armed{},fired{},expired{},valid{};} probe{store.port(),*deadline,phase};
        CredentialPort delayed{&probe,[](void const* opaque) noexcept -> std::optional<ApiCredential>{
            auto& p=*const_cast<Probe*>(static_cast<Probe const*>(opaque));
            if(p.armed&&!p.fired&&++p.reads==p.delay_read){
                p.fired=true;
                const auto before=platform_monotonic_tick();
                if(before&&*before<p.deadline)
                    std::this_thread::sleep_for(std::chrono::microseconds(p.deadline-*before+10000));
                const auto after=platform_monotonic_tick();p.expired=after&&*after>=p.deadline;
                const auto current=p.source.current();p.valid=current.has_value();return current;
            }
            return p.source.current();
        }};
        ChallengeEntropy entropy{};entropy.fill(0x31);
        ChallengeEntropyPort source{&entropy,[](void* p,ChallengeEntropy& out) noexcept{
            out=*static_cast<ChallengeEntropy*>(p);return true;
        }};
        ChallengeClient client(delayed,pin,seed,source);
        SignedReplyServer server(wifi.port(),store.port(),status.port(),modes,5000000,server_seed);
        ChallengeTcp tcp(client,ChallengeClock::platform),peer(server,ChallengeClock::platform);
        TcpPair pair;const int cf=pair.client,sf=pair.server;pair.client=-1;
        auto now=platform_monotonic_tick();
        if(!now||*now>=*deadline||!peer.begin_server(pair.release(),t,*deadline,now)||
           !tcp.begin_client(OwnedStream(cf),{t,ApiOperation::status,0,*deadline},*deadline,now))
            ::thm::qualification::test_diagnostic::abort_at();
        ChallengeTcpResult sent{T::pending,{}};
        for(unsigned n=0;n<200&&sent.progress==T::pending;++n){
            sent=peer.step(platform_monotonic_tick());
            if(sent.progress==T::pending)usleep(1000);
        }
        check(sent.progress==T::sent&&closed_fd(sf),"signed peer sends timely reply");
        ChallengeTcpResult result{T::pending,{}};
        for(unsigned n=0;n<200&&result.progress==T::pending;++n){
            probe.reads=0;probe.armed=true;
            result=tcp.step(platform_monotonic_tick());
            probe.armed=false;
            if(probe.fired)break; // detect a false pending result on the late read itself
            if(result.progress==T::pending)usleep(1000);
        }
        const bool late=phase!=0;
        const bool verified=result.progress==T::verified&&result.claim&&
            result.claim->claim().claim==ClaimedReply::status;
        const bool refused=result.progress==T::refused&&!result.claim;
        const bool released=closed_fd(cf);
        check(probe.fired==late&&probe.expired==late&&(!late||probe.valid),
              "live credential returns across expected cutoff");
        check((late?refused:verified)&&released&&!client.awaiting(platform_monotonic_tick())&&
              !tcp.step(platform_monotonic_tick()).claim,"client response cutoff and exact terminal cleanup");
        std::printf("THERMION_CLIENT_REPLY_CUTOFF phase=%u verified=%d refused=%d expired=%d released=%d\n",
            phase,verified,refused,probe.expired,released);
    }
}
// The real authority callback can cross the accepted connection's
// deadline before handing the descriptor to the platform server.
void challenge_server_handoff_cutoff_tests(){
    using namespace thm::qualification;
    using T=ChallengeTcpProgress;
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr NetworkIdentity id{1,1};
    constexpr SessionToken t{L::http,id,1,1};
    for(bool late:{false,true}){
        const auto start=platform_monotonic_tick();
        const auto deadline=platform_deadline(start,1000000);
        const auto expiry=platform_deadline(start,5000000);
        if(!start||!deadline||!expiry)::thm::qualification::test_diagnostic::abort_at();
        NetworkStatusOwner wifi(5000000);ApiCredentialOwner store;thm::MockModes modes(7);
        ApiModeStatusOwner status(modes,5000000);
        thm::ModeEvidence ev{*start,7,true,true};(void)modes.observe(ev);
        if(!wifi.submit({id,1,*start,LinkPhase::addressed},start)||
           !store.install({1,key,epoch,id,L::http,1,*expiry,true,true},0,true)||!status.capture(ev))::thm::qualification::test_diagnostic::abort_at();
        struct Gate {CredentialPort source;NetworkTick deadline;bool armed{},late,fired{},expired{},valid{};}
            gate{store.port(),*deadline,false,late};
        CredentialPort delayed{&gate,[](void const* opaque) noexcept -> std::optional<ApiCredential>{
            auto& g=*const_cast<Gate*>(static_cast<Gate const*>(opaque));
            if(g.armed&&!g.fired){
                g.fired=true;
                if(g.late){
                    const auto before=platform_monotonic_tick();
                    if(before&&*before<g.deadline)
                        std::this_thread::sleep_for(std::chrono::microseconds(g.deadline-*before+10000));
                }
                const auto after=platform_monotonic_tick();g.expired=after&&*after>=g.deadline;
                const auto current=g.source.current();g.valid=current.has_value();return current;
            }
            return g.source.current();
        }};
        ChallengeEntropy entropy{};entropy.fill(0x31);
        ChallengeEntropyPort source{&entropy,[](void* p,ChallengeEntropy& out) noexcept{
            out=*static_cast<ChallengeEntropy*>(p);return true;
        }};
        ChallengeClient client(store.port(),pin,seed,source);
        SignedReplyServer server(wifi.port(),delayed,status.port(),modes,5000000,server_seed);
        ChallengeTcp tcp(server,ChallengeClock::platform);
        TcpPair pair;const int sf=pair.server;
        auto now=platform_monotonic_tick();
        if(!now||*now>=*deadline)::thm::qualification::test_diagnostic::abort_at();
        auto request=client.begin({t,ApiOperation::status,0,*deadline},*deadline,now);
        if(!request)::thm::qualification::test_diagnostic::abort_at();
        gate.armed=true;
        auto incoming=pair.release();
        const bool accepted=tcp.begin_server(std::move(incoming),t,*deadline,now);
        gate.armed=false;
        const bool released=closed_fd(sf);
        check(gate.fired&&gate.valid&&gate.expired==late,"server handoff authority valid at return");
        check(accepted==!late&&!incoming.valid()&&released==late,
              "expired server handoff refuses and releases before dispatch");
        bool done{};
        if(late){
            done=pair.eof()&&tcp.step(platform_monotonic_tick()).progress==T::refused;
        }else{
            if(!pair.send_request({reinterpret_cast<char const*>(request->data()),request->size()})||
               shutdown(pair.client,SHUT_WR)!=0)::thm::qualification::test_diagnostic::abort_at();
            ChallengeTcpResult result{T::pending,{}};
            for(unsigned n=0;n<200&&result.progress==T::pending;++n){
                result=tcp.step(platform_monotonic_tick());
                if(result.progress==T::pending)usleep(1000);
            }
            std::array<std::uint8_t,260> received{};std::size_t used{};bool eof{};
            while(used<received.size()){
                const auto n=recv(pair.client,received.data()+used,received.size()-used,0);
                if(n<=0){eof=n==0;break;}used+=static_cast<std::size_t>(n);
            }
            const auto claim=client.finish(std::span(received).first(used),eof,platform_monotonic_tick());
            done=result.progress==T::sent&&closed_fd(sf)&&claim&&claim->claim().claim==ClaimedReply::status;
        }
        check(done,"server handoff terminal disposition and timely signed reply");
        std::printf("THERMION_SERVER_HANDOFF_CUTOFF late=%d accepted=%d expired=%d immediate_release=%d terminal_ok=%d\n",
            late,accepted,gate.expired,released,done);
    }
}
void challenge_server_cutoff_tests(){
    using namespace thm::qualification;
    using T=ChallengeTcpProgress;
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr NetworkIdentity id{1,1};
    constexpr SessionToken t{L::http,id,1,1};
    for(bool late:{false,true}){
        const auto start=platform_monotonic_tick();
        const auto deadline=platform_deadline(start,500000);
        const auto expiry=platform_deadline(start,5000000);
        if(!start||!deadline||!expiry)::thm::qualification::test_diagnostic::abort_at();
        NetworkStatusOwner wifi(5000000);ApiCredentialOwner store;thm::MockModes modes(7);
        ApiModeStatusOwner status(modes,5000000);
        thm::ModeEvidence ev{*start,7,true,true};(void)modes.observe(ev);
        if(!wifi.submit({id,1,*start,LinkPhase::addressed},start)||
           !store.install({1,key,epoch,id,L::http,1,*expiry,true,true},0,true)||!status.capture(ev))::thm::qualification::test_diagnostic::abort_at();
        struct Probe {ApiStatusPort source;NetworkTick deadline;bool late,seen{},valid{},expired{};} probe{status.port(),*deadline,late};
        ApiStatusPort delayed{&probe,[](void* p,std::optional<NetworkTick> now) noexcept {
            auto& x=*static_cast<Probe*>(p);x.seen=true;
            if(x.late){
                const auto before=platform_monotonic_tick();
                if(before&&*before<x.deadline)
                    std::this_thread::sleep_for(std::chrono::microseconds(x.deadline-*before+10000));
            }
            const auto after=platform_monotonic_tick();
            x.expired=after&&*after>=x.deadline;
            auto receipt=x.source.current(now);x.valid=receipt.has_value();return receipt;
        }};
        ChallengeEntropy entropy{};entropy.fill(0x31);
        ChallengeEntropyPort source{&entropy,[](void* p,ChallengeEntropy& out) noexcept{out=*static_cast<ChallengeEntropy*>(p);return true;}};
        ChallengeClient client(store.port(),pin,seed,source);
        SignedReplyServer server(wifi.port(),store.port(),delayed,modes,5000000,server_seed);
        ChallengeTcp tcp(server,ChallengeClock::platform);
        TcpPair pair;
        const auto now=platform_monotonic_tick();
        if(!now||*now>=*deadline||!tcp.begin_server(pair.release(),t,*deadline,now))::thm::qualification::test_diagnostic::abort_at();
        auto request=client.begin({t,ApiOperation::status,0,*deadline},*deadline,now);
        if(!request||!pair.send_request({reinterpret_cast<char const*>(request->data()),request->size()})||
           shutdown(pair.client,SHUT_WR)!=0)::thm::qualification::test_diagnostic::abort_at();
        auto result=ChallengeTcpResult{T::pending,{}};
        for(unsigned i=0;i<200&&result.progress==T::pending;++i){
            result=tcp.step(platform_monotonic_tick());
            if(result.progress==T::pending)usleep(1000);
        }
        std::array<std::uint8_t,260> bytes{};
        std::size_t used=0;bool eof=false;
        while(used<bytes.size()){
            const auto n=recv(pair.client,bytes.data()+used,bytes.size()-used,0);
            if(n<=0){eof=n==0;break;}
            used+=static_cast<std::size_t>(n);
        }
        check(probe.seen&&probe.valid&&probe.expired==late,"signed server cutoff crossed only in delayed provider with valid receipt");
        check(eof&&result.progress==(late?T::refused:T::sent)&&(late?used==0:used>0),
            "signed server cutoff refuses late wire bytes and closes actual TCP");
        if(!late)check(client.finish(std::span(bytes).first(used),true,platform_monotonic_tick()).has_value(),
            "timely signed server reply verifies");
        std::printf("THERMION_SERVER_CUTOFF late=%d progress=%u bytes=%zu eof=%d expired=%d valid=%d\n",
            late,static_cast<unsigned>(result.progress),used,eof,probe.expired,probe.valid);
    }
}
void challenge_tcp_tests(){
    using namespace thm::qualification;
    using T=ChallengeTcpProgress;
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr NetworkIdentity id{1,1};
    SessionToken t{L::http,id,1,1};
    NetworkStatusOwner wifi(20);ApiCredentialOwner store;thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&store.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"TCP challenge setup");
    thm::ModeEvidence ev{0,7,true,true};auto ready=modes.observe(ev);
    check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==thm::ModeResult::admitted_mock&&status.capture(ev),"TCP challenge status");
    unsigned counter{};
    ChallengeEntropyPort source{&counter,[](void* p,ChallengeEntropy& out) noexcept{out.fill(static_cast<std::uint8_t>(++*static_cast<unsigned*>(p)));return true;}};
    ChallengeClient client(store.port(),pin,seed,source);
    SignedReplyServer server(wifi.port(),store.port(),status.port(),modes,5,server_seed);
    ChallengeTcp c(client),s(server);
    auto take_client=[](TcpPair& p){auto fd=p.client;p.client=-1;return OwnedStream(fd);};
    auto req=[&](ApiOperation op=ApiOperation::status){return ApiRequest{t,op,op==ApiOperation::stop?modes.view().generation:0,5};};
    auto pump=[](ChallengeTcp& x,NetworkTick now){ChallengeTcpResult result{T::pending,{}};
        for(unsigned i=0;i<200&&result.progress==T::pending;++i){result=x.step(now);if(result.progress==T::pending)usleep(1000);}
        return result;};
    {TcpPair p;int cf=p.client,sf=p.server;
     check(s.begin_server(p.release(),t,5,0)&&s.step(0).progress==T::pending,"server waits for bytes");
     check(c.begin_client(take_client(p),req(),110,100),"TCP client sends challenge and half closes");
     check(pump(s,0).progress==T::sent&&closed_fd(sf),"server sends signed reply and closes");
     auto result=pump(c,100);check(result.progress==T::verified&&result.claim&&result.claim->claim().claim==ClaimedReply::status&&closed_fd(cf),"client verifies actual TCP reply");
     check(!c.step(100).claim,"claim one shot");}
    ++t.operation;
    {TcpPair p;int sf=p.server;check(s.begin_server(p.release(),t,5,0),"short frame begin");
     check(p.send_request("x")&&shutdown(p.client,SHUT_WR)==0,"short frame EOF");
     check(pump(s,0).progress==T::refused&&closed_fd(sf)&&p.eof(),"short frame silent close");}
    {TcpPair p;int sf=p.server;check(s.begin_server(p.release(),t,5,0),"oversize begin");
     check(p.send_request(std::string(220,'x')),"oversize bytes");
     check(pump(s,0).progress==T::refused&&closed_fd(sf),"oversize closes before dispatch");}
    {TcpPair p;int cf=p.client;
     check(c.begin_client(take_client(p),req(),101,100),"deadline begin");
     check(c.step(101).progress==T::refused&&closed_fd(cf)&&!client.begin(req(),110,101),"deadline closes and burns client token");}
    ++t.operation;
    {TcpPair p;int cf=p.client;check(c.begin_client(take_client(p),req(),110,101),"forged reply begin");
     // Read until client's write EOF before responding with a legacy HTTP reply.
     std::array<char,256> buf{};std::size_t received=0;bool eof=false;
     for(unsigned i=0;i<8&&p.readable(p.server);++i){
         auto n=recv(p.server,buf.data(),buf.size(),MSG_DONTWAIT);
         if(n==0){eof=true;break;}if(n<0)break;received+=static_cast<std::size_t>(n);
     }
     check(eof&&received==challenged_request_size,"request and half close received");
     constexpr std::string_view legacy="HTTP/1.1 200 OK\r\n\r\n";
     check(send(p.server,legacy.data(),legacy.size(),MSG_NOSIGNAL)==static_cast<ssize_t>(legacy.size())&&shutdown(p.server,SHUT_WR)==0,"legacy reply");
     auto result=pump(c,101);check(result.progress==T::refused&&!result.claim&&closed_fd(cf),"no legacy fallback");}
    ++t.operation;
    {TcpPair p;check(s.begin_server(p.release(),t,5,0)&&c.begin_client(take_client(p),req(ApiOperation::stop),110,101),"TCP mock STOP begin");
     check(pump(s,0).progress==T::sent&&modes.view().stop_asserted(),"mock STOP only");
     auto result=pump(c,101);check(result.claim&&result.claim->claim().claim==ClaimedReply::mock_stop,"verified TCP mock claim");}
    ++t.operation;
    {TcpPair p;check(s.begin_server(p.release(),t,5,0)&&c.begin_client(take_client(p),req(),110,101),"stale status begin");
     check(pump(s,0).progress==T::refused,"post STOP stale snapshot rejected");
     check(pump(c,101).progress==T::refused,"stale status produces no verified reply");}
    check(status.capture(ev)&&modes.view().stop_asserted(),"refresh stopped snapshot");
    ++t.operation;
    {TcpPair p;auto frame=client.begin(req(),110,101);
     if(!frame)::thm::qualification::test_diagnostic::abort_at();
     check(s.begin_server(p.release(),t,5,0),"fragmented begin");
     std::string_view data(reinterpret_cast<char const*>(frame->data()),frame->size());
     check(p.send_request(data.substr(0,17)),"fragment one");
     check(s.step(0).progress==T::pending,"partial no dispatch");
     check(p.send_request(data.substr(17)),"remaining request");
     check(s.step(0).progress==T::pending&&s.step(0).progress==T::pending,"complete without EOF no dispatch");
     check(shutdown(p.client,SHUT_WR)==0&&pump(s,0).progress==T::sent,"EOF permits dispatch");
     std::array<std::uint8_t,260> received{};std::size_t used{};bool eof=false;
     for(unsigned i=0;i<8&&used<received.size()&&p.readable(p.client);++i){
         auto n=recv(p.client,received.data()+used,received.size()-used,MSG_DONTWAIT);
         if(n==0){eof=true;break;}if(n<0)break;used+=static_cast<std::size_t>(n);
     }
     auto claim=client.finish(std::span(received).first(used),eof,101);
     check(claim&&claim->claim().claim==ClaimedReply::status&&claim->claim().intent==0,"fragmented response verifies refreshed stopped snapshot");}
    ++t.operation;
    // Deliberately violate the exclusive-driver contract to verify stale
    // adapter cleanup cannot consume a different valid pending operation.
    for(unsigned scenario=0;scenario<2;++scenario){
        TcpPair abandoned;TcpPair fresh;
        int old_fd=abandoned.client;
        ChallengeTcp current(client);
        {
            ChallengeTcp old(client);
            check(old.begin_client(take_client(abandoned),req(),110,101)&&client.cancel(101),
                  "old TCP operation explicitly abandoned");
            ++t.operation;
            check(s.begin_server(fresh.release(),t,5,0)&&
                  current.begin_client(take_client(fresh),req(),110,101),
                  "new TCP operation starts on same client");
            if(scenario==0)check(old.step(101).progress==T::refused&&closed_fd(old_fd),
                                 "stale TCP step closes only its own socket");
            // Scenario 1 exercises stale destructor without a prior step.
        }
        check(closed_fd(old_fd)&&client.awaiting(101),
              "stale TCP cleanup preserves new pending operation");
        check(pump(s,0).progress==T::sent&&pump(current,101).progress==T::verified,
              "new TCP response verifies after stale cleanup");
        ++t.operation;
    }
    {TcpPair p;int cf=p.client,sf=p.server;check(s.begin_server(p.release(),t,5,0)&&c.begin_client(take_client(p),req(),110,101),"rotation both waiting");
     auto next=epoch;next[0]=8;check(store.install({2,key,next,id,L::http,1,10,true,true},1,true),"TCP rotate");
     check(c.step(101).progress==T::refused&&closed_fd(cf),"rotation retires waiting client");
     check(s.step(0).progress==T::refused&&closed_fd(sf)&&!server.public_key(),"rotation retires waiting server");}
}
// A valid credential preflight can return after the original local
// operation budget. The real listener must see no stale connection.
void challenge_client_connect_cutoff_tests(){
    using namespace thm::qualification;
    using A=ChallengeAccept;using T=ChallengeTcpProgress;
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr NetworkIdentity id{1,1};
    constexpr SessionToken t{L::http,id,1,1};
    for(bool late:{false,true}){
        const auto start=platform_monotonic_tick();
        const auto deadline=platform_deadline(start,1000000);
        const auto expiry=platform_deadline(start,5000000);
        if(!start||!deadline||!expiry)::thm::qualification::test_diagnostic::abort_at();
        NetworkStatusOwner wifi(5000000);ApiCredentialOwner store;thm::MockModes modes(7);
        ApiModeStatusOwner status(modes,5000000);
        thm::ModeEvidence ev{*start,7,true,true};(void)modes.observe(ev);
        if(!wifi.submit({id,1,*start,LinkPhase::addressed},start)||
           !store.install({1,key,epoch,id,L::http,1,*expiry,true,true},0,true)||!status.capture(ev))
            ::thm::qualification::test_diagnostic::abort_at();
        struct Gate {CredentialPort source;NetworkTick deadline;bool late,armed{},fired{},expired{},valid{};
            unsigned entropy_reads{};} gate{store.port(),*deadline,late};
        CredentialPort delayed{&gate,[](void const* opaque) noexcept -> std::optional<ApiCredential>{
            auto& g=*const_cast<Gate*>(static_cast<Gate const*>(opaque));
            if(g.armed&&!g.fired){
                g.fired=true;
                if(g.late){
                    const auto before=platform_monotonic_tick();
                    if(before&&*before<g.deadline)
                        std::this_thread::sleep_for(std::chrono::microseconds(g.deadline-*before+10000));
                }
                const auto after=platform_monotonic_tick();g.expired=after&&*after>=g.deadline;
                const auto current=g.source.current();g.valid=current.has_value();return current;
            }
            return g.source.current();
        }};
        ChallengeEntropyPort entropy{&gate,[](void* opaque,ChallengeEntropy& out) noexcept{
            auto& g=*static_cast<Gate*>(opaque);++g.entropy_reads;out.fill(0x31);return true;
        }};
        ChallengeClient client(delayed,pin,seed,entropy);
        ChallengeListener listener(wifi.port(),store.port(),status.port(),modes,5000000,server_seed,
                                   ChallengeClock::platform);
        LocalClientExchange exchange(client,ChallengeClock::platform);
        auto now=platform_monotonic_tick();
        if(!now||*now>=*deadline||!listener.open(*expiry,now)||!listener.port())::thm::qualification::test_diagnostic::abort_at();
        const auto request=ApiRequest{t,ApiOperation::status,0,*deadline};
        gate.armed=true;
        const bool started=exchange.begin(listener.port(),request,*deadline,platform_monotonic_tick());
        gate.armed=false;
        check(gate.fired&&gate.valid&&gate.expired==late&&started==!late,
              "valid connect preflight cannot start after cutoff");
        const bool unreserved=!client.awaiting(platform_monotonic_tick())&&gate.entropy_reads==0;
        check(unreserved,"preflight cutoff leaves operation and entropy unreserved");
        auto accepted=A::pending;
        // On the late path, use the still-live listener's own future
        // deadline to detect even a queued connection that was closed.
        for(unsigned j=0;j<20&&accepted==A::pending;++j){
            accepted=listener.accept_once(t,late?*expiry:*deadline,platform_monotonic_tick());
            if(accepted==A::pending)usleep(1000);
        }
        const bool queued=accepted==A::accepted;
        check(accepted==(late?A::pending:A::accepted),"real listener sees only timely connection");
        bool terminal_ok{};
        if(late){
            const auto fresh=platform_monotonic_tick();
            const bool terminal=exchange.step(fresh).progress==T::refused&&
                !exchange.begin(listener.port(),request,*expiry,fresh)&&gate.entropy_reads==0;
            // The failed exchange itself cannot retry. A separate local
            // qualification reservation proves its watermark was untouched.
            const auto witness=client.begin({t,ApiOperation::status,0,*expiry},*expiry,
                                           platform_monotonic_tick());
            terminal_ok=terminal&&witness.has_value()&&gate.entropy_reads==1&&
                client.cancel(platform_monotonic_tick());
        }else{
            ChallengeTcpResult result{T::pending,{}};
            for(unsigned j=0;j<200&&result.progress==T::pending;++j){
                result=exchange.step(platform_monotonic_tick());
                if(result.progress==T::pending){(void)listener.step(platform_monotonic_tick());usleep(1000);}
            }
            terminal_ok=result.progress==T::verified&&result.claim&&
                result.claim->claim().claim==ClaimedReply::status&&gate.entropy_reads==1&&
                !client.awaiting(platform_monotonic_tick())&&
                exchange.step(platform_monotonic_tick()).progress==T::refused;
        }
        check(terminal_ok,"timely signed exchange or late unreserved terminal refusal");
        std::printf("THERMION_CLIENT_CONNECT_CUTOFF late=%d started=%d expired=%d queued=%d unreserved=%d terminal_ok=%d\n",
                    late,started,gate.expired,queued,unreserved,terminal_ok);
    }
}
// Native link-wrap keeps the real socket return (including errno), and
// delays only its delivery to the owner. No fabricated readiness or clock.
void challenge_transport_pending_cutoff_tests(){
    using namespace thm::qualification;
    using namespace thm::qualification::native_test;
    using T=ChallengeTcpProgress;using C=ConnectedClientStart;
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr NetworkIdentity id{1,1};constexpr SessionToken token{L::http,id,1,1};
    const auto observed=[](SocketBoundaryProbe const& p){
        return p.calls==1&&p.before&&p.after&&*p.before<p.deadline&&
            *p.after>=*p.before&&(*p.after>=p.deadline)==p.late;
    };
    for(bool data:{false,true})for(bool late:{false,true}){
        const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,1000000),
            expiry=platform_deadline(start,5000000);
        if(!start||!deadline||!expiry)::thm::qualification::test_diagnostic::abort_at();
        NetworkStatusOwner wifi(5000000);ApiCredentialOwner store;thm::MockModes modes(7);
        ApiModeStatusOwner status(modes,5000000);
        thm::ModeEvidence ev{*start,7,true,true};(void)modes.observe(ev);
        if(!wifi.submit({id,1,*start,LinkPhase::addressed},start)||
           !store.install({1,key,epoch,id,L::http,1,*expiry,true,true},0,true)||!status.capture(ev))::thm::qualification::test_diagnostic::abort_at();
        struct Counter{ApiModeStatusOwner& status;unsigned calls{};} counted{status};
        ApiStatusPort status_port{&counted,[](void* p,std::optional<NetworkTick> now) noexcept{
            auto& x=*static_cast<Counter*>(p);++x.calls;return x.status.port().current(now);
        }};
        SignedReplyServer server(wifi.port(),store.port(),status_port,modes,5000000,server_seed);
        ChallengeTcp tcp(server,ChallengeClock::platform);TcpPair pair;const int fd=pair.server;
        if(!tcp.begin_server(pair.release(),token,*deadline,platform_monotonic_tick()))::thm::qualification::test_diagnostic::abort_at();
        if(data&&!pair.send_request("G"))::thm::qualification::test_diagnostic::abort_at(); // actual positive non-EOF receipt
        SocketBoundaryProbe probe{SocketBoundary::receive,fd,*deadline,late};
        ChallengeTcpResult result;
        const auto entry=platform_monotonic_tick();
        if(!entry||*entry>=*deadline)::thm::qualification::test_diagnostic::abort_at();
        {SocketBoundaryScope scope(probe);result=tcp.step(entry);}
        const bool actual=data?probe.result==1:probe.result<0&&(probe.error==EAGAIN||probe.error==EWOULDBLOCK);
        const bool released=closed_fd(fd);
        check(observed(probe)&&actual,"actual server recv result and monotonic completion");
        check(result.progress==(late?T::refused:T::pending)&&!result.claim&&released==late,
              "server never publishes pending after receive cutoff");
        tcp.cancel(platform_monotonic_tick());
        const auto after=platform_monotonic_tick();
        const bool retained=after&&addressed_identity(wifi.current(after),after)==id&&store.port().current().has_value()&&
            server.public_key().has_value()&&counted.calls==0;
        check(closed_fd(fd)&&pair.eof()&&retained,"server exact descriptor release without dispatch or shared retirement");
        std::printf("THERMION_SERVER_RECV_PENDING_CUTOFF data=%d late=%d actual=%d expired=%d refused=%d released=%d shared=%d\n",
            data,late,actual,probe.after&&*probe.after>=*deadline,result.progress==T::refused,released,retained);
    }
    for(bool connector_first:{false,true})for(bool late:{false,true}){
        // Linux loopback listen(0) admits one completed connection; retain
        // it without accept so the next actual nonblocking connect is pending.
        const int lfd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);OwnedStream listener(lfd);
        sockaddr_in address{};address.sin_family=AF_INET;address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        socklen_t length=sizeof(address);
        if(lfd<0||bind(lfd,reinterpret_cast<sockaddr*>(&address),length)||
           listen(lfd,0)||getsockname(lfd,reinterpret_cast<sockaddr*>(&address),&length))::thm::qualification::test_diagnostic::abort_at();
        const int blocker_fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);OwnedStream blocker(blocker_fd);
        if(blocker_fd<0||connect(blocker_fd,reinterpret_cast<sockaddr*>(&address),length))::thm::qualification::test_diagnostic::abort_at();
        const auto start=platform_monotonic_tick(),shorter=platform_deadline(start,1000000),
            longer=platform_deadline(start,2000000),expiry=platform_deadline(start,5000000);
        if(!start||!shorter||!longer||!expiry)::thm::qualification::test_diagnostic::abort_at();
        const auto connector_deadline=connector_first?*shorter:*longer;
        const auto operation_deadline=connector_first?*longer:*shorter;
        ApiCredentialOwner store;
        if(!store.install({1,key,epoch,id,L::http,1,*expiry,true,true},0,true))::thm::qualification::test_diagnostic::abort_at();
        unsigned entropy_reads{};
        ChallengeEntropyPort entropy{&entropy_reads,[](void* p,ChallengeEntropy& out) noexcept{
            ++*static_cast<unsigned*>(p);out.fill(0x31);return true;
        }};
        ChallengeClient client(store.port(),pin,seed,entropy);ChallengeTcp tcp(client,ChallengeClock::platform);
        LoopbackConnector connector;
        if(!connector.begin(ntohs(address.sin_port),connector_deadline,platform_monotonic_tick()))::thm::qualification::test_diagnostic::abort_at();
        SocketBoundaryProbe probe{SocketBoundary::connect_poll,-1,*shorter,late};
        const auto entry=platform_monotonic_tick();
        if(!entry||*entry>=*shorter)::thm::qualification::test_diagnostic::abort_at();
        C result;
        {SocketBoundaryScope scope(probe);result=tcp.start_connected_client(connector,
            {token,ApiOperation::status,0,operation_deadline},operation_deadline,entry);}
        const bool actual=probe.result==0&&probe.fd>=0;
        const bool released=probe.fd>=0&&closed_fd(probe.fd);
        check(observed(probe)&&actual,"real loopback connect poll pending at shorter cutoff");
        check(result==(late?C::refused:C::pending)&&released==late&&entropy_reads==0&&
              !client.awaiting(platform_monotonic_tick()),"connect pending cutoff releases without signing or reservation");
        connector.cancel();
        const bool terminal=probe.fd>=0&&closed_fd(probe.fd)&&
            connector.step(platform_monotonic_tick())==LoopbackConnectProgress::refused&&
            store.port().current().has_value()&&entropy_reads==0;
        check(terminal,"exact connector release and terminal no retry");
        std::printf("THERMION_CONNECT_POLL_PENDING_CUTOFF connector_first=%d late=%d actual=%d expired=%d refused=%d released=%d terminal=%d\n",
            connector_first,late,actual,probe.after&&*probe.after>=*shorter,result==C::refused,released,terminal);
    }
}
// Actual send/half-close results are delayed only on return to the owner.
// A late local refusal cannot retract bytes or undo an already applied mock STOP.
void challenge_transport_send_cutoff_tests(){
    using namespace thm::qualification;
    using namespace thm::qualification::native_test;
    using T=ChallengeTcpProgress;
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr NetworkIdentity id{1,1};constexpr SessionToken token{L::http,id,1,1};
    const auto observed=[](SocketBoundaryProbe const& p){
        return p.calls==1&&p.before&&p.after&&*p.before<p.deadline&&
            *p.after>=*p.before&&(*p.after>=p.deadline)==p.late;
    };
    const auto read_peer=[](TcpPair& pair,int fd,std::array<std::uint8_t,260>& bytes){
        std::size_t used{};bool eof{};
        for(unsigned n=0;n<8&&used<bytes.size()&&pair.readable(fd);++n){
            const auto r=recv(fd,bytes.data()+used,bytes.size()-used,MSG_DONTWAIT);
            if(r<=0){eof=r==0;break;}used+=static_cast<std::size_t>(r);
        }
        return std::pair{used,eof};
    };
    for(bool half_close:{false,true})for(bool late:{false,true}){
        const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,1000000),
            expiry=platform_deadline(start,5000000);
        if(!start||!deadline||!expiry)::thm::qualification::test_diagnostic::abort_at();
        ApiCredentialOwner store;
        if(!store.install({1,key,epoch,id,L::http,1,*expiry,true,true},0,true))::thm::qualification::test_diagnostic::abort_at();
        unsigned entropy_reads{};
        ChallengeEntropyPort entropy{&entropy_reads,[](void* p,ChallengeEntropy& out) noexcept{
            out.fill(static_cast<std::uint8_t>(++*static_cast<unsigned*>(p)));return true;
        }};
        ChallengeClient client(store.port(),pin,seed,entropy);ChallengeTcp tcp(client,ChallengeClock::platform);
        TcpPair pair;const int fd=pair.client;pair.client=-1;
        SocketBoundaryProbe probe{half_close?SocketBoundary::write_shutdown:SocketBoundary::transmit,fd,*deadline,late};
        const ApiRequest request{token,ApiOperation::status,0,*expiry};
        bool started{};
        {SocketBoundaryScope scope(probe);started=tcp.begin_client(OwnedStream(fd),request,*deadline,platform_monotonic_tick());}
        const bool released=closed_fd(fd);
        const bool actual=observed(probe)&&probe.send_calls==1&&
            (half_close?probe.result==0:probe.result==static_cast<std::ptrdiff_t>(challenged_request_size));
        const bool shutdown_expected=half_close||!late;
        check(actual,"client real send or shutdown result and elapsed cutoff");
        check(started==!late&&released==late&&probe.shutdown_calls==static_cast<unsigned>(shutdown_expected)&&
              entropy_reads==1,"client cutoff refuses and releases; no new explicit shutdown after late send");
        // Close the timely control as well; close can itself produce a TCP FIN.
        tcp.cancel(platform_monotonic_tick());
        std::array<std::uint8_t,260> bytes{};
        const auto [used,eof]=read_peer(pair,pair.server,bytes);
        const auto decoded=decode_challenge_request(token,std::span(bytes).first(used),eof);
        check(eof&&used==challenged_request_size&&decoded&&decoded->proof.request.token==token,
              "actual request bytes and EOF remain observable even after late local refusal");
        const auto now=platform_monotonic_tick();
        auto next=token;++next.operation;
        const bool burned=!client.begin(request,*expiry,now)&&entropy_reads==1;
        const bool available=client.begin({next,ApiOperation::status,0,*expiry},*expiry,now).has_value();
        const bool terminal=closed_fd(fd)&&tcp.step(now).progress==T::refused&&burned&&available&&
            entropy_reads==2&&client.cancel(now)&&store.port().current().has_value();
        check(terminal,"client exact cleanup preserves burned token and shared credential");
        std::printf("THERMION_CLIENT_SEND_COMPLETION_CUTOFF shutdown=%d late=%d actual=%d expired=%d started=%d released=%d shutdown_calls=%u bytes=%zu eof=%d terminal=%d\n",
            half_close,late,actual,probe.after&&*probe.after>=*deadline,started,released,probe.shutdown_calls,used,eof,terminal);
    }
    for(bool stop:{false,true})for(bool late:{false,true}){
        const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,1000000),
            expiry=platform_deadline(start,5000000);
        if(!start||!deadline||!expiry)::thm::qualification::test_diagnostic::abort_at();
        NetworkStatusOwner wifi(5000000);ApiCredentialOwner store;thm::MockModes modes(7);
        ApiModeStatusOwner status(modes,5000000);
        thm::ModeEvidence ev{*start,7,true,true};const auto ready=modes.observe(ev);
        if(!wifi.submit({id,1,*start,LinkPhase::addressed},start)||
           !store.install({1,key,epoch,id,L::http,1,*expiry,true,true},0,true)||
           modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,*expiry},ev)!=thm::ModeResult::admitted_mock||
           !status.capture(ev))::thm::qualification::test_diagnostic::abort_at();
        const auto generation=modes.view().generation;
        ChallengeEntropy entropy{};entropy.fill(0x31);
        ChallengeEntropyPort source{&entropy,[](void* p,ChallengeEntropy& out) noexcept{
            out=*static_cast<ChallengeEntropy*>(p);return true;
        }};
        ChallengeClient client(store.port(),pin,seed,source);
        SignedReplyServer server(wifi.port(),store.port(),status.port(),modes,5000000,server_seed);
        ChallengeTcp tcp(server,ChallengeClock::platform);TcpPair pair;const int fd=pair.server;
        const auto now=platform_monotonic_tick();
        if(!tcp.begin_server(pair.release(),token,*deadline,now))::thm::qualification::test_diagnostic::abort_at();
        // The peer has its own longer deadline, so it can actually verify
        // already transmitted bytes on either local-completion outcome.
        auto request=client.begin({token,stop?ApiOperation::stop:ApiOperation::status,stop?generation:0,*expiry},*expiry,now);
        if(!request||!pair.send_request({reinterpret_cast<char const*>(request->data()),request->size()})||
           shutdown(pair.client,SHUT_WR)!=0)::thm::qualification::test_diagnostic::abort_at();
        SocketBoundaryProbe probe{SocketBoundary::transmit,fd,*deadline,late};
        ChallengeTcpResult result{T::pending,{}};
        {SocketBoundaryScope scope(probe);
         for(unsigned n=0;n<200&&result.progress==T::pending;++n){
             result=tcp.step(platform_monotonic_tick());if(result.progress==T::pending)usleep(1000);
         }}
        const bool released=closed_fd(fd);
        std::array<std::uint8_t,260> bytes{};
        const auto [used,eof]=read_peer(pair,pair.client,bytes);
        const bool actual=observed(probe)&&probe.send_calls==1&&probe.shutdown_calls==0&&
            used>0&&probe.result==static_cast<std::ptrdiff_t>(used);
        check(actual,"server real complete send and elapsed cutoff");
        check(result.progress==(late?T::refused:T::sent)&&released&&!result.claim,
              "server cannot publish sent after original cutoff");
        const auto after=platform_monotonic_tick();
        const auto claim=client.finish(std::span(bytes).first(used),eof,after);
        const bool verified=claim&&claim->claim().claim==(stop?ClaimedReply::mock_stop:ClaimedReply::status);
        check(eof&&verified,"already transmitted signed response is verifiable in independent peer budget");
        const bool effect=stop?modes.view().stop_asserted()&&modes.view().generation!=generation:
            !modes.view().stop_asserted()&&modes.view().generation==generation;
        const auto after_generation=modes.view().generation;
        const bool retained=effect&&after&&addressed_identity(wifi.current(after),after)==id&&
            store.port().current().has_value()&&server.public_key().has_value()&&
            !server.handle_wire(token,*request,true,after)&&modes.view().generation==after_generation&&
            tcp.step(after).progress==T::refused&&closed_fd(fd);
        check(retained,"mock STOP effect or status remains; no rollback or redispatch on local refusal");
        std::printf("THERMION_SERVER_SEND_COMPLETION_CUTOFF stop=%d late=%d actual=%d expired=%d refused=%d released=%d bytes=%zu eof=%d verified=%d effect=%d retained=%d\n",
            stop,late,actual,probe.after&&*probe.after>=*deadline,result.progress==T::refused,released,used,eof,verified,effect,retained);
    }
}
// Delay only the return from real close on the exact operation descriptor.
void challenge_transport_close_cutoff_tests(){
    using namespace thm::qualification;
    using namespace thm::qualification::native_test;
    using T=ChallengeTcpProgress;
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr NetworkIdentity id{1,1};constexpr SessionToken token{L::http,id,1,1};
    for(bool client_side:{false,true})for(bool stop:{false,true})for(bool late:{false,true}){
        const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,1000000),
            expiry=platform_deadline(start,5000000);
        if(!start||!deadline||!expiry)::thm::qualification::test_diagnostic::abort_at();
        NetworkStatusOwner wifi(5000000);ApiCredentialOwner store;thm::MockModes modes(7);
        ApiModeStatusOwner status(modes,5000000);
        thm::ModeEvidence ev{*start,7,true,true};const auto ready=modes.observe(ev);
        if(!wifi.submit({id,1,*start,LinkPhase::addressed},start)||
           !store.install({1,key,epoch,id,L::http,1,*expiry,true,true},0,true)||
           modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,*expiry},ev)!=thm::ModeResult::admitted_mock||
           !status.capture(ev))::thm::qualification::test_diagnostic::abort_at();
        const auto generation=modes.view().generation;
        unsigned entropy_reads{};
        ChallengeEntropyPort source{&entropy_reads,[](void* p,ChallengeEntropy& out) noexcept{
            out.fill(static_cast<std::uint8_t>(++*static_cast<unsigned*>(p)));return true;
        }};
        ChallengeClient client(store.port(),pin,seed,source);
        SignedReplyServer server(wifi.port(),store.port(),status.port(),modes,5000000,server_seed);
        ChallengeTcp client_tcp(client,ChallengeClock::platform),server_tcp(server,ChallengeClock::platform);
        TcpPair pair;const int fd=client_side?pair.client:pair.server;
        const int peer=client_side?pair.server:pair.client;
        const int client_fd=pair.client;pair.client=-1;
        const ApiRequest request{token,stop?ApiOperation::stop:ApiOperation::status,stop?generation:0,*expiry};
        if(!server_tcp.begin_server(pair.release(),token,client_side?*expiry:*deadline,platform_monotonic_tick())||
           !client_tcp.begin_client(OwnedStream(client_fd),request,client_side?*deadline:*expiry,platform_monotonic_tick()))::thm::qualification::test_diagnostic::abort_at();
        SocketBoundaryProbe probe{SocketBoundary::descriptor_close,fd,*deadline,late};
        const auto pump=[](ChallengeTcp& tcp){
            ChallengeTcpResult result{T::pending,{}};
            for(unsigned n=0;n<200&&result.progress==T::pending;++n){
                result=tcp.step(platform_monotonic_tick());if(result.progress==T::pending)usleep(1000);
            }
            return result;
        };
        ChallengeTcpResult server_result{},client_result{};
        if(client_side){
            server_result=pump(server_tcp);
            {SocketBoundaryScope scope(probe);client_result=pump(client_tcp);}
        }else{
            {SocketBoundaryScope scope(probe);server_result=pump(server_tcp);}
            client_result=pump(client_tcp);
        }
        const auto result=client_side?client_result:server_result;
        const auto actual=probe.calls==1&&probe.result==0&&probe.before&&probe.after&&
            *probe.before<*deadline&&*probe.after>=*probe.before&&(*probe.after>=*deadline)==late;
        check(actual,"real exact close completed; return crossed cutoff only in late case");
        check(result.progress==(late?T::refused:(client_side?T::verified:T::sent))&&
              result.claim.has_value()==(client_side&&!late),"post-close completion and claim respect original cutoff");
        check(closed_fd(fd)&&closed_fd(peer),"both actual descriptors released");
        check(client_side?server_result.progress==T::sent:
              client_result.progress==T::verified&&client_result.claim&&
              client_result.claim->claim().claim==(stop?ClaimedReply::mock_stop:ClaimedReply::status),
              "opposite endpoint completed under its independent longer budget");
        const bool effect=stop?modes.view().stop_asserted()&&modes.view().generation!=generation:
            !modes.view().stop_asserted()&&modes.view().generation==generation;
        const auto now=platform_monotonic_tick();auto next=token;++next.operation;
        const bool retained=effect&&now&&addressed_identity(wifi.current(now),now)==id&&store.port().current().has_value()&&
            !client.begin(request,*expiry,now)&&entropy_reads==1&&
            client.begin({next,ApiOperation::status,0,*expiry},*expiry,now).has_value()&&client.cancel(now);
        check(retained,"preserve actual mock effect, burned client operation and shared authority");
        check(client_tcp.step(now).progress==T::refused&&server_tcp.step(now).progress==T::refused,
              "no duplicate completion after close");
        std::printf("THERMION_SIGNED_CLOSE_CUTOFF client=%d stop=%d late=%d actual=%d refused=%d claim=%d released=%d effect=%d retained=%d\n",
            client_side,stop,late,actual,result.progress==T::refused,result.claim.has_value(),closed_fd(fd),effect,retained);
    }
}
// Real accept return under the original reservation; empty queue must
// not burn a token, while a successfully accepted late peer must burn it.
void challenge_listener_accept_cutoff_tests(){
    using namespace thm::qualification;
    using namespace thm::qualification::native_test;
    using A=ChallengeAccept;using T=ChallengeTcpProgress;
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr NetworkIdentity id{1,1};constexpr SessionToken token{L::http,id,1,1};
    for(bool reserved:{false,true})for(bool queued:{false,true})for(bool late:{false,true}){
        const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,1000000),
            expiry=platform_deadline(start,5000000);
        if(!start||!deadline||!expiry)::thm::qualification::test_diagnostic::abort_at();
        NetworkStatusOwner wifi(5000000);ApiCredentialOwner store;thm::MockModes modes(7);
        ApiModeStatusOwner status(modes,5000000);
        thm::ModeEvidence ev{*start,7,true,true};(void)modes.observe(ev);
        if(!wifi.submit({id,1,*start,LinkPhase::addressed},start)||
           !store.install({1,key,epoch,id,L::http,1,*expiry,true,true},0,true)||!status.capture(ev))::thm::qualification::test_diagnostic::abort_at();
        struct Reads{CredentialPort source;unsigned count{};} reads{store.port()};
        CredentialPort borrowed{&reads,[](void const* p) noexcept -> std::optional<ApiCredential>{
            auto& x=*const_cast<Reads*>(static_cast<Reads const*>(p));++x.count;return x.source.current();
        }};
        ChallengeListener listener(wifi.port(),borrowed,status.port(),modes,5000000,server_seed,ChallengeClock::platform);
        if(!listener.open(*expiry,platform_monotonic_tick())||
           (reserved&&!listener.reserve(token,*deadline,platform_monotonic_tick())))::thm::qualification::test_diagnostic::abort_at();
        const int peer=queued?socket(AF_INET,SOCK_STREAM,IPPROTO_TCP):-1;
        OwnedStream peer_owner(peer);
        if(queued){
            sockaddr_in address{};address.sin_family=AF_INET;address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
            address.sin_port=htons(listener.port());
            if(peer<0||connect(peer,reinterpret_cast<sockaddr*>(&address),sizeof(address)))::thm::qualification::test_diagnostic::abort_at();
        }
        reads.count=0;
        SocketBoundaryProbe probe{SocketBoundary::accept_result,-1,*deadline,late};
        A raw=A::rejected;ChallengeTcpResult result{};
        {SocketBoundaryScope scope(probe);
         if(reserved)result=listener.poll_reserved(platform_monotonic_tick());
         else raw=listener.accept_once(token,*deadline,platform_monotonic_tick());}
        const bool actual=probe.calls==1&&probe.fd>=0&&probe.before&&probe.after&&
            *probe.before<*deadline&&*probe.after>=*probe.before&&(*probe.after>=*deadline)==late&&
            (queued?probe.result>=0:probe.result<0&&(probe.error==EAGAIN||probe.error==EWOULDBLOCK));
        check(actual,"actual accept result and original cutoff");
        const auto accepted_fd=queued?static_cast<int>(probe.result):-1;
        const bool accepted_released=queued&&closed_fd(accepted_fd);
        const bool listener_released=closed_fd(probe.fd);
        const bool disposition=reserved?result.progress==(late?T::refused:T::pending):
            raw==(late?A::rejected:queued?A::accepted:A::pending);
        check(disposition&&(!queued||accepted_released==late)&&listener_released==(reserved&&late),
              "late accept releases exact peer; reserved expiry drains listener");
        const unsigned boundary_reads=reads.count;
        check(!late||boundary_reads==1,"late accept starts no further live authority callback");
        bool witness{};
        if(reserved)witness=late?!listener.port():listener.port()!=0;
        else if(queued){
            witness=listener.accept_once(token,*expiry,platform_monotonic_tick())==A::rejected;
        }else{
            witness=listener.reserve(token,*expiry,platform_monotonic_tick());
        }
        check(witness,"accepted operation remains burned; empty raw poll consumes no operation");
        listener.stop();
        const auto now=platform_monotonic_tick();
        check(closed_fd(probe.fd)&&(!queued||closed_fd(accepted_fd))&&now&&
              addressed_identity(wifi.current(now),now)==id&&store.port().current().has_value(),
              "explicit cleanup preserves shared authority");
        std::printf("THERMION_SIGNED_ACCEPT_CUTOFF reserved=%d queued=%d late=%d actual=%d disposition=%d peer_released=%d listener_released=%d reads=%u witness=%d\n",
                    reserved,queued,late,actual,disposition,accepted_released,listener_released,boundary_reads,witness);
    }
}
// A real local listener must never advertise an expired port.
void challenge_listener_open_cutoff_tests(){
    using namespace thm::qualification;
    using namespace thm::qualification::native_test;
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr NetworkIdentity id{1,1};
    for(unsigned phase:{0U,1U,2U})for(bool late:{false,true}){
        const auto start=platform_monotonic_tick(),deadline=platform_deadline(start,1000000),
            expiry=platform_deadline(start,5000000);
        if(!start||!deadline||!expiry)::thm::qualification::test_diagnostic::abort_at();
        NetworkStatusOwner wifi(5000000);ApiCredentialOwner store;thm::MockModes modes(7);
        ApiModeStatusOwner status(modes,5000000);
        thm::ModeEvidence ev{*start,7,true,true};(void)modes.observe(ev);
        if(!wifi.submit({id,1,*start,LinkPhase::addressed},start)||
           !store.install({1,key,epoch,id,L::http,1,*expiry,true,true},0,true)||!status.capture(ev))::thm::qualification::test_diagnostic::abort_at();
        struct Gate{CredentialPort source;NetworkTick deadline;unsigned reads{},delay_at{};bool armed{},late{},expired{},valid{};};
        Gate gate{store.port(),*deadline,0,phase==0?1U:phase==2?2U:0U,false,late,false,false};
        CredentialPort borrowed{&gate,[](void const* opaque) noexcept -> std::optional<ApiCredential>{
            auto& g=*const_cast<Gate*>(static_cast<Gate const*>(opaque));
            if(g.armed&&++g.reads==g.delay_at){
                if(g.late){
                    const auto before=platform_monotonic_tick();
                    if(before&&*before<g.deadline)
                        std::this_thread::sleep_for(std::chrono::microseconds(g.deadline-*before+10000));
                }
                const auto after=platform_monotonic_tick();g.expired=after&&*after>=g.deadline;
                const auto current=g.source.current();g.valid=current.has_value();return current;
            }
            return g.source.current();
        }};
        ChallengeListener listener(wifi.port(),borrowed,status.port(),modes,5000000,server_seed,ChallengeClock::platform);
        gate.armed=true;
        SocketBoundaryProbe probe{SocketBoundary::socket_create,-1,*deadline,phase==1&&late};
        bool opened{};
        {SocketBoundaryScope scope(probe);opened=listener.open(*deadline,platform_monotonic_tick());}
        gate.armed=false;
        const bool expected_socket=phase!=0||!late;
        const bool actual=expected_socket?probe.calls==1&&probe.result>=0&&probe.before&&probe.after&&
            *probe.before<*deadline&&(*probe.after>=*deadline)==(phase==1&&late):probe.calls==0;
        check(actual,"real listener socket call only within original lifetime");
        check(phase==1?gate.reads==(late?1U:2U):gate.valid&&gate.expired==late&&
              gate.reads==(phase==0&&late?1U:2U),"late preflight or socket skips further credential observation");
        check(opened==!late&&(listener.port()!=0)==!late&&
              (!expected_socket||closed_fd(probe.fd)==late),"expired listener never publishes port; exact created descriptor released");
        check(!listener.open(*expiry,platform_monotonic_tick()),"listener not reopened after any attempt");
        listener.stop();
        const auto now=platform_monotonic_tick();
        check((!expected_socket||closed_fd(probe.fd))&&now&&addressed_identity(wifi.current(now),now)==id&&
              store.port().current().has_value(),"open refusal and explicit cleanup preserve shared authority");
        std::printf("THERMION_SIGNED_LISTENER_OPEN_CUTOFF phase=%u late=%d actual=%d opened=%d reads=%u socket=%u released=%d\n",
                    phase,late,actual,opened,gate.reads,probe.calls,!expected_socket||closed_fd(probe.fd));
    }
}
// A successful borrowed credential read can outlive the original operation
// deadline before listener admission. Use the actual monotonic clock and a
// real queued TCP peer; a later explicit raw probe witnesses the watermark.
void challenge_listener_admission_cutoff_tests(){
    using namespace thm::qualification;
    using A=ChallengeAccept;using T=ChallengeTcpProgress;
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr NetworkIdentity id{1,1};
    constexpr SessionToken t{L::http,id,1,1};
    // 0: reservation, 1: raw accept with a queued TCP peer,
    // 2: reserved poll with an empty queue.
    for(unsigned phase:{0U,1U,2U})for(bool late:{false,true}){
        const auto start=platform_monotonic_tick();
        const auto deadline=platform_deadline(start,1000000);
        const auto expiry=platform_deadline(start,5000000);
        if(!start||!deadline||!expiry)::thm::qualification::test_diagnostic::abort_at();
        NetworkStatusOwner wifi(5000000);ApiCredentialOwner store;thm::MockModes modes(7);
        ApiModeStatusOwner status(modes,5000000);
        thm::ModeEvidence ev{*start,7,true,true};(void)modes.observe(ev);
        if(!wifi.submit({id,1,*start,LinkPhase::addressed},start)||
           !store.install({1,key,epoch,id,L::http,1,*expiry,true,true},0,true)||!status.capture(ev))::thm::qualification::test_diagnostic::abort_at();
        struct Gate {CredentialPort source;NetworkTick deadline;bool late,armed{},fired{},expired{},valid{};
            unsigned reads{};} gate{store.port(),*deadline,late};
        CredentialPort delayed{&gate,[](void const* opaque) noexcept -> std::optional<ApiCredential>{
            auto& g=*const_cast<Gate*>(static_cast<Gate const*>(opaque));
            if(g.armed){
                ++g.reads;
                if(!g.fired){
                    g.fired=true;
                    if(g.late){
                        const auto before=platform_monotonic_tick();
                        if(before&&*before<g.deadline)
                            std::this_thread::sleep_for(std::chrono::microseconds(g.deadline-*before+10000));
                    }
                    const auto after=platform_monotonic_tick();g.expired=after&&*after>=g.deadline;
                    const auto current=g.source.current();g.valid=current.has_value();return current;
                }
            }
            return g.source.current();
        }};
        ChallengeListener listener(wifi.port(),delayed,status.port(),modes,5000000,server_seed,
                                   ChallengeClock::platform);
        auto now=platform_monotonic_tick();
        if(!now||*now>=*deadline||!listener.open(*expiry,now)||!listener.port())::thm::qualification::test_diagnostic::abort_at();
        if(phase==2&&!listener.reserve(t,*deadline,platform_monotonic_tick()))::thm::qualification::test_diagnostic::abort_at();
        const int fd=phase==1?socket(AF_INET,SOCK_STREAM,IPPROTO_TCP):-1;
        OwnedStream peer(fd);
        if(phase==1){
            sockaddr_in address{};address.sin_family=AF_INET;
            address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);address.sin_port=htons(listener.port());
            if(fd<0||connect(fd,reinterpret_cast<sockaddr*>(&address),sizeof(address)))::thm::qualification::test_diagnostic::abort_at();
        }
        now=platform_monotonic_tick();
        if(!now||*now>=*deadline)::thm::qualification::test_diagnostic::abort_at();
        gate.armed=true;
        const bool admitted=phase==0?listener.reserve(t,*deadline,now):
            phase==1?listener.accept_once(t,*deadline,now)==A::accepted:
            listener.poll_reserved(now).progress==T::pending;
        gate.armed=false;
        check(gate.fired&&gate.valid&&gate.expired==late,"listener cutoff valid authority completion");
        check(admitted==!late&&(!late||gate.reads==1),"listener admission refuses late authority without another callback");
        bool witness{};
        if(phase==0){
            // A late reservation never obtains the slot. A timely one
            // remains immutable until explicit cancellation.
            witness=listener.port()&&listener.reserve(t,*expiry,platform_monotonic_tick())==late;
        }else if(phase==1){
            // A late raw accept has not taken the queued peer or consumed
            // the token. A timely accept owns it, refusing duplicate admission.
            char byte{};const auto read=recv(fd,&byte,1,MSG_DONTWAIT);
            const auto error=errno;
            const bool queued=read<0&&(error==EAGAIN||error==EWOULDBLOCK);
            const auto result=listener.accept_once(t,*expiry,platform_monotonic_tick());
            witness=queued&&result==(late?A::accepted:A::rejected);
        }else{
            // The issued reservation path is terminal on refusal, draining
            // its listener, rather than reporting a stale pending result.
            witness=late?!listener.port()&&listener.poll_reserved(platform_monotonic_tick()).progress==T::refused:
                listener.port()!=0;
        }
        const auto after=platform_monotonic_tick();
        check(witness&&after&&addressed_identity(wifi.port().current(after),after)==id&&store.port().current().has_value(),
              "listener admission slot, ownership and shared authority preserved");
        std::printf("THERMION_LISTENER_ADMISSION_CUTOFF phase=%u late=%d admitted=%d expired=%d witness=%d reads=%u\n",
                    phase,late,admitted,gate.expired,witness,gate.reads);
        listener.stop();
    }
}
void challenge_listener_tests(){
    using namespace thm::qualification;
    using A=ChallengeAccept;using T=ChallengeTcpProgress;
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    constexpr NetworkIdentity id{1,1};
    NetworkStatusOwner wifi(20);ApiCredentialOwner store;thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    check(wifi.submit({id,1,0,LinkPhase::addressed},0)&&store.install({1,key,epoch,id,L::http,1,10,true,true},0,true),"challenge listener setup");
    thm::ModeEvidence ev{0,7,true,true};(void)modes.observe(ev);check(status.capture(ev),"challenge listener capture");
    // Actual native OS entropy, not the deterministic lifecycle fixture.
    PlatformEntropy entropy;
    ChallengeClient client(store.port(),pin,seed,entropy.port());ChallengeTcp tcp(client);
    auto supplied=server_seed;
    struct MutatingSeed {CredentialPort source;AuthKey* input;AuthKey replacement;};
    MutatingSeed context{store.port(),&supplied,{}};
    CredentialPort port_source{&context,[](void const* p) noexcept -> std::optional<ApiCredential>{
        auto const& x=*static_cast<MutatingSeed const*>(p);
        *x.input=x.replacement;return x.source.current();
    }};
    ChallengeListener listener(wifi.port(),port_source,status.port(),modes,5,supplied);
    check(!nonzero_auth_bytes(supplied),"listener provider changes caller seed");
    {
        context.replacement=server_seed;
        ChallengeListener invalid(wifi.port(),port_source,status.port(),modes,5,supplied);
        check(supplied==server_seed&&!invalid.open(9,0)&&!invalid.port(),"provider cannot replace initially invalid listener seed");
        context.replacement={};
    }
    SessionToken t{L::http,id,1,1};
    check(listener.open(9,0)&&listener.port()&&!listener.open(9,0),"challenge listener open once");
    if(!listener.port())::thm::qualification::test_diagnostic::abort_at();
    auto port=listener.port();
    check(listener.accept_once(t,5,0)==A::pending,"empty accept does not burn");
    check(listener.accept_once(t,10,0)==A::rejected,"deadline ceiling");
    auto wrong=t;++wrong.session;
    check(listener.accept_once(wrong,5,0)==A::rejected,"wrong session");
    auto pump=[](auto& x,NetworkTick now){ChallengeTcpResult result{T::pending,{}};
        for(unsigned i=0;i<200&&result.progress==T::pending;++i){result=x.step(now);if(result.progress==T::pending)usleep(1000);}
        return result;};
    {LoopbackConnector connector;
     using C=LoopbackConnectProgress;
     check(connector.begin(port,110,100)&&!connector.begin(port,110,100),"one nonblocking client connect attempt");
     auto progress=C::pending;
     for(unsigned i=0;i<200&&progress==C::pending;++i){progress=connector.step(100);if(progress==C::pending)usleep(1000);}
     check(progress==C::connected,"candidate connector confirms actual local TCP");
     auto stream=connector.take(100);
     check(stream&&stream->valid()&&!connector.take(100)&&connector.step(100)==C::refused,"one connected descriptor transfer");
     if(!stream)::thm::qualification::test_diagnostic::abort_at();
     check(listener.accept_once(t,5,0)==A::accepted&&listener.accept_once(t,5,0)==A::rejected,"single active accept");
     check(tcp.begin_client(static_cast<OwnedStream&&>(*stream),{t,ApiOperation::status,0,5},110,100)&&!stream->valid(),"client through candidate connector");
     check(pump(listener,0).progress==T::sent,"listener signs response");
     auto result=pump(tcp,100);check(result.claim&&result.claim->claim().claim==ClaimedReply::status,"actual listener verified response");
     check(listener.accept_once(t,5,0)==A::rejected,"completed reservation burned");}
    ++t.operation;
    {
        using Start=ConnectedClientStart;
        auto request=ApiRequest{t,ApiOperation::status,0,5};
        LoopbackConnector absent;
        check(tcp.start_connected_client(absent,request,110,100)==Start::refused&&
              !client.awaiting(100),"absent connection does not reserve request");
        LoopbackConnector connector;
        check(connector.begin(port,110,100),"integrated connector starts");
        auto progress=Start::pending;
        bool pending_unreserved=true;
        for(unsigned i=0;i<200&&progress==Start::pending;++i){
            progress=tcp.start_connected_client(connector,request,110,100);
            if(progress==Start::pending){
                pending_unreserved=pending_unreserved&&!client.awaiting(100);
                usleep(1000);
            }
        }
        check(pending_unreserved&&progress==Start::started&&client.awaiting(100),"connected handoff reserves once");
        check(tcp.start_connected_client(connector,request,110,100)==Start::refused&&
              client.awaiting(100),"busy transport preserves live reservation");
        check(listener.accept_once(t,5,0)==A::accepted,"integrated connected request accepted");
        check(pump(listener,0).progress==T::sent,"integrated server sends");
        auto result=pump(tcp,100);
        check(result.claim&&result.claim->claim().claim==ClaimedReply::status,
              "integrated connected request verified");
        check(tcp.start_connected_client(connector,request,110,100)==Start::refused&&
              !client.awaiting(100),"consumed connector cannot reserve again");
    }
    ++t.operation;
    {
        // The new owner snapshots the request once; later caller mutations
        // and duplicate begins cannot change its operation or intent.
        LocalClientExchange exchange(client);
        auto request=ApiRequest{t,ApiOperation::status,0,5};
        auto wrong_token=t;++wrong_token.session;
        check(!listener.reserve(wrong_token,5,0)&&listener.reserve(t,5,0),
              "server reserves only matching trusted token");
        check(listener.poll_reserved(0).progress==T::pending&&
              !listener.reserve(wrong_token,5,0),"pending server reservation immutable");
        check(exchange.begin(port,request,110,100)&&!client.awaiting(100),
              "owned exchange connects without reserving");
        ++request.token.operation;request.operation=ApiOperation::stop;
        check(!exchange.begin(port,request,120,100),"owned exchange refuses replacement request");
        check(listener.accept_once(t,5,0)==A::rejected&&listener.step(0).progress==T::refused,
              "raw accept and step cannot bypass reserved path");
        ChallengeTcpResult result{T::pending,{}};
        for(unsigned i=0;i<200&&result.progress==T::pending;++i){
            result=exchange.step(100);
            if(result.progress==T::pending){(void)listener.poll_reserved(0);usleep(1000);}
        }
        check(result.progress==T::verified&&result.claim&&result.claim->claim().claim==ClaimedReply::status,
              "owned exchange verifies immutable original status request");
        check(!listener.reserve(t,5,0)&&listener.poll_reserved(0).progress==T::refused,
              "completed server reservation burned and terminal result consumed");
        check(exchange.step(100).progress==T::refused&&!client.awaiting(100)&&
              !exchange.begin(port,request,120,100),"owned exchange terminal no retry");
    }
    ++t.operation;
    {
        // Separate listener: cancellation must not consume an operation or
        // leave a queued connection on the primary test listener.
        ChallengeListener isolated(wifi.port(),store.port(),status.port(),modes,5,server_seed);
        check(isolated.open(9,0),"owned cancel fixture");
        auto valid=ApiRequest{t,ApiOperation::status,0,5};
        auto wrong_session=valid;++wrong_session.token.session;
        auto replay=valid;--replay.token.operation;
        auto invalid_status=valid;invalid_status.mode_generation=1;
        auto invalid_expiry=valid;invalid_expiry.expiry=11;
        auto invalid_lane=valid;invalid_lane.token.lane=L::mqtt;
        for(auto invalid:std::array{wrong_session,replay,invalid_status,invalid_expiry,invalid_lane}){
            LocalClientExchange rejected(client);
            check(!rejected.begin(isolated.port(),invalid,110,100)&&
                  rejected.step(100).progress==T::refused&&!client.awaiting(100),
                  "preflight refuses invalid request without reservation");
            check(isolated.accept_once(t,5,0)==A::pending,"preflight refusal opens no socket");
        }
        LocalClientExchange canceled(client);
        check(canceled.begin(isolated.port(),{t,ApiOperation::status,0,5},110,100),
              "owned cancel connects");
        canceled.cancel(100);
        check(canceled.step(100).progress==T::refused&&!client.awaiting(100)&&
              !canceled.begin(isolated.port(),{t,ApiOperation::status,0,5},110,100),
              "cancel before handoff leaves no reservation and no retry");
    }
    // Cancellation, deadline and destruction after the actual reservation
    // must clear pending state without releasing the operation watermark.
    for(unsigned scenario=0;scenario<3;++scenario){
        ChallengeListener isolated(wifi.port(),store.port(),status.port(),modes,5,server_seed);
        check(isolated.open(9,0),"post-handoff fixture");
        auto request=ApiRequest{t,ApiOperation::status,0,5};
        const NetworkTick now=100+scenario*10U;
        {
            LocalClientExchange exchange(client);
            check(exchange.begin(isolated.port(),request,now+10,now),"post-handoff connects");
            bool reserved=false;
            for(unsigned i=0;i<200&&!reserved;++i){
                auto progress=exchange.step(now).progress;
                if(progress!=T::pending)break;
                reserved=client.awaiting(now);
                if(!reserved)usleep(1000);
            }
            check(reserved,"actual operation reserved");
            if(scenario==0){
                exchange.cancel(now);
                check(exchange.step(now).progress==T::refused,"active cancellation terminal");
            }else if(scenario==1){
                check(exchange.step(now+10).progress==T::refused,"active deadline terminal");
            }
            // Scenario 2 exercises implicit cleanup at scope exit.
        }
        const auto final_now=now+(scenario==1?10U:0U);
        check(!client.awaiting(final_now)&&!client.begin(request,final_now+10,final_now),
              "terminal active exchange clears pending but burns operation");
        ++t.operation;
    }
    {LocalClient peer(port);check(listener.accept_once(t,5,0)==A::accepted,"legacy peer accepted");
     check(peer.write("HTTP/1.1 200 OK\r\n\r\n"),"legacy frame");
     check(pump(listener,0).progress==T::refused&&peer.closed_without_data(),"legacy has no fallback");
     check(listener.accept_once(t,5,0)==A::rejected,"malformed accepted reservation burned");}
    ++t.operation;
    {LocalClient peer(port);check(listener.accept_once(t,2,0)==A::accepted,"idle connection");
     check(listener.step(2).progress==T::refused&&peer.closed_without_data(),"idle timeout closes");
     check(listener.accept_once(t,5,2)==A::rejected,"timeout reservation burned");}
    ++t.operation;
    {LocalClient peer(port);check(listener.accept_once(t,5,2)==A::accepted,"next fresh operation");
     LocalClient queued(port);auto next=epoch;next[0]=8;
     check(store.install({2,key,next,id,L::http,1,10,true,true},1,true),"listener rotation");
     check(listener.step(2).progress==T::refused&&peer.closed_without_data()&&queued.closed_without_data(),"rotation closes active and queue");
     check(!listener.port()&&!listener.open(9,2)&&listener.accept_once(t,5,2)==A::retired,"permanent retirement");}
    {
        // This case advances to tick 4; subsequent independent cases start
        // at tick 2. Never roll back the shared NetworkStatusOwner clock.
        NetworkStatusOwner expiry_wifi(20);
        check(expiry_wifi.submit({id,1,0,LinkPhase::addressed},0),
              "isolated server reservation expiry network");
        ChallengeListener expiring(expiry_wifi.port(),store.port(),status.port(),modes,5,server_seed);
        auto expiry_token=t;++expiry_token.operation;
        check(expiring.open(9,2)&&expiring.reserve(expiry_token,4,2)&&
              expiring.poll_reserved(2).progress==T::pending,"pending server deadline fixture");
        if(!expiring.port())::thm::qualification::test_diagnostic::abort_at();
        LocalClient queued(expiring.port());
        check(expiring.poll_reserved(4).progress==T::refused&&!expiring.port()&&
              queued.closed_without_data()&&!expiring.reserve(expiry_token,5,4),
              "expired pending reservation drains queue and retires");
        check(expiry_wifi.current(4).has_value()&&wifi.current(2).has_value(),
              "reservation expiry preserves independent network clocks");
    }
    {ChallengeListener missing(wifi.port(),store.port(),status.port(),modes,5,{});
     check(!missing.open(9,2)&&!missing.port(),"invalid signer no socket");}
    {ChallengeListener exp(wifi.port(),store.port(),status.port(),modes,5,server_seed);
     check(exp.open(4,2)&&exp.step(4).progress==T::refused&&!exp.port(),"listener exact expiry");}
    {ChallengeListener reg(wifi.port(),store.port(),status.port(),modes,5,server_seed);
     check(reg.open(9,4)&&reg.step(3).progress==T::refused&&!reg.port()&&!reg.open(9,5),"clock regression permanent");}
    {ChallengeListener stopped(wifi.port(),store.port(),status.port(),modes,5,server_seed);
     check(stopped.open(9,4),"stop setup");if(!stopped.port())::thm::qualification::test_diagnostic::abort_at();
     LocalClient peer(stopped.port());stopped.stop();
     check(!stopped.port()&&peer.closed_without_data()&&!stopped.open(9,4),"explicit stop closes queue");}
    // Fresh isolated listeners prevent refused connector attempts from
    // interfering with another session's pending accept queue.
    using C=LoopbackConnectProgress;
    {LoopbackConnector invalid;
     check(!invalid.begin(0,5,0)&&!invalid.begin(port,5,0)&&!invalid.take(0),"zero port terminal refusal");}
    {LoopbackConnector missing;
     check(!missing.begin(port,5,std::nullopt)&&missing.step(0)==C::refused,"missing connector clock");}
    {LoopbackConnector expired;
     check(!expired.begin(port,5,5)&&!expired.take(5),"exclusive start deadline");}
    for(unsigned scenario=0;scenario<3;++scenario){
        ChallengeListener isolated(wifi.port(),store.port(),status.port(),modes,5,server_seed);
        check(isolated.open(9,4),"connector refusal listener");if(!isolated.port())::thm::qualification::test_diagnostic::abort_at();
        LoopbackConnector connector;
        check(connector.begin(isolated.port(),110,100),"connector refusal started");
        if(scenario==0)check(connector.step(110)==C::refused&&!connector.take(110),"connector deadline closes");
        if(scenario==1)check(connector.step(99)==C::refused&&!connector.take(100),"connector clock rollback closes");
        if(scenario==2){connector.cancel();check(connector.step(100)==C::refused&&!connector.take(100),"connector cancel closes");}
        check(!connector.begin(isolated.port(),120,100),"terminal connector cannot retry");
    }
}
}
int exchange_fixture() noexcept;
void platform_entropy_tests(){
    using namespace thm::qualification;
    PlatformEntropy native;
    auto p=native.port();ChallengeEntropy sample{},zero{};
    check(p.fill(p.context,sample)&&sample!=zero,"actual Linux nonblocking CSPRNG");
    struct Lease {std::uint64_t generation{1};unsigned calls{};bool revoke_after{};};
    auto reader=[](void const* p) noexcept -> std::uint64_t{
        auto& x=*const_cast<Lease*>(static_cast<Lease const*>(p));
        ++x.calls;if(x.revoke_after&&x.calls==2)return 0;
        return x.generation;
    };
    Lease lease;PlatformEntropy guarded({&lease,reader});p=guarded.port();
    check(p.fill(p.context,sample)&&sample!=zero&&lease.calls==2,"authority checked around actual read");
    lease.generation=2;sample.fill(9);
    check(!p.fill(p.context,sample)&&sample==zero&&lease.calls==3,"lease generation replacement denies output");
    lease.generation=1;check(!p.fill(p.context,sample)&&lease.calls==3,"retired source cannot recover");
    Lease revoked;revoked.revoke_after=true;PlatformEntropy changing({&revoked,reader});p=changing.port();sample.fill(9);
    check(!p.fill(p.context,sample)&&sample==zero&&revoked.calls==2,"post-read revocation discards sample");
    Lease absent;absent.generation=0;PlatformEntropy denied({&absent,reader});p=denied.port();sample.fill(9);
    check(!p.fill(p.context,sample)&&sample==zero&&absent.calls==1,"no lease refuses before read");
    PlatformEntropy malformed({&lease,nullptr});p=malformed.port();sample.fill(9);
    check(!p.fill(p.context,sample)&&sample==zero,"malformed authority fails closed");
    struct AliasedLease {
        ChallengeEntropy* output;
        unsigned calls{};
        unsigned revoke_at{};
        ChallengeEntropyPort nested{};
        bool nested_denied{};
    };
    auto aliased=[](void const* p) noexcept -> std::uint64_t{
        auto& x=*const_cast<AliasedLease*>(static_cast<AliasedLease const*>(p));
        ++x.calls;x.output->fill(0xA5);
        if(x.nested.fill){
            ChallengeEntropy nested;nested.fill(0xCC);
            x.nested_denied=!x.nested.fill(x.nested.context,nested)&&nested==ChallengeEntropy{};
        }
        return x.calls==x.revoke_at?0U:1U;
    };
    for(unsigned revoke_at:{1U,2U}){
        AliasedLease alias{&sample,0,revoke_at};
        PlatformEntropy source({&alias,aliased});p=source.port();
        sample.fill(9);
        check(!p.fill(p.context,sample)&&sample==zero&&alias.calls==revoke_at,"failure clears output after authority callback mutation");
        alias.revoke_at=0;
        check(!p.fill(p.context,sample)&&sample==zero&&alias.calls==revoke_at,"mutating authority failure permanently retires");
    }
    AliasedLease alias{&sample};
    PlatformEntropy reentrant({&alias,aliased});p=reentrant.port();alias.nested=p;
    check(p.fill(p.context,sample)&&sample!=zero&&alias.calls==2&&alias.nested_denied,"nested entropy call denied without corrupting outer result");
}
void peer_provision_tests(){
    using namespace thm::qualification;
    // Public RFC test seeds only; independently generate the authority key.
    constexpr AuthKey server_seed{0x4c,0xcd,0x08,0x9b,0x28,0xff,0x96,0xda,0x9d,0xb6,0xc3,0x46,0xec,0x11,0x4e,0x0f,0x5b,0x8a,0x31,0x9f,0x35,0xab,0xa6,0x24,0xda,0x8c,0xf6,0xed,0x4f,0xb8,0xa6,0xfb};
    constexpr AuthKey pin{0x3d,0x40,0x17,0xc3,0xe8,0x43,0x89,0x5a,0x92,0xb7,0x0a,0xa7,0x4d,0x1b,0x7e,0xbc,0x9c,0x98,0x2c,0xcf,0x2e,0xc4,0x96,0x8c,0xc0,0xcd,0x55,0xf1,0x2a,0xf4,0x66,0x0c};
    AuthKey authority_seed{};authority_seed.fill(0x71);AuthKey root{};
    std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)> k(EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519,nullptr,authority_seed.data(),authority_seed.size()),EVP_PKEY_free);
    std::size_t size=root.size();
    if(!k||EVP_PKEY_get_raw_public_key(k.get(),root.data(),&size)!=1||size!=root.size())::thm::qualification::test_diagnostic::abort_at();
    AuthKey scope{1,2,3};constexpr NetworkIdentity id{1,1};
    PeerProvision record{{1,key,epoch,id,L::http,1,10,true,true},pin};
    auto sign_record=[&](AuthKey const& scope_id,PeerProvision const& p){
        std::string bytes="THM-PROVISION-V1";
        auto add=[&](auto const& v){bytes.append(reinterpret_cast<char const*>(v.data()),v.size());};
        auto u64=[&](std::uint64_t v){for(unsigned i=64;i;){i-=8;bytes.push_back(static_cast<char>((v>>i)&255U));}};
        auto const& c=p.credential;
        add(scope_id);u64(c.generation);add(c.key);add(c.epoch);add(p.server_pin);
        u64(c.network.link);u64(c.network.address);u64(c.session);u64(c.expiry);
        bytes.push_back(static_cast<char>(c.lane));bytes.push_back(static_cast<char>(c.status));bytes.push_back(static_cast<char>(c.stop));
        auto actual=encode_peer_provision(scope_id,p);
        check(std::string_view(reinterpret_cast<char const*>(actual.data()),actual.size())==bytes,"independent provisioning transcript");
        AuthSignature signature{};std::size_t n=signature.size();
        std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
        if(!ctx||EVP_DigestSignInit(ctx.get(),nullptr,nullptr,nullptr,k.get())!=1||
           EVP_DigestSign(ctx.get(),signature.data(),&n,reinterpret_cast<unsigned char const*>(bytes.data()),bytes.size())!=1||n!=signature.size())::thm::qualification::test_diagnostic::abort_at();
        return signature;
    };
    auto sig=sign_record(scope,record);
    {
        PeerProvisionOwner issuer(root,scope);
        check(!issuer.issue_local_request(ApiOperation::status,0,5,0,true),"issuer without authority refused");
        check(issuer.install(record,sig,0,0,true),"issuer signed provision installed");
        check(!issuer.issue_local_request(ApiOperation::status,0,5,0,false)&&
              !issuer.issue_local_request(ApiOperation::status,1,5,0,true)&&
              !issuer.issue_local_request(ApiOperation::stop,0,5,0,true)&&
              !issuer.issue_local_request(ApiOperation::status,0,0,0,true)&&
              !issuer.issue_local_request(ApiOperation::status,0,11,0,true),
              "issuer denies approval shape and expiry violations");
        auto first=issuer.issue_bound_request(ApiOperation::status,0,5,0,true);
        auto second=issuer.issue_bound_request(ApiOperation::status,0,5,0,true);
        check(first&&second&&first->token()==SessionToken{L::http,id,1,1}&&
              second->token()==SessionToken{L::http,id,1,2},"issuer derives matching session and monotonic operations");
        if(!first||!second)::thm::qualification::test_diagnostic::abort_at();
        NetworkStatusOwner local_wifi(20);thm::MockModes local_modes(7);
        ApiModeStatusOwner local_status(local_modes,3);PlatformEntropy local_entropy;
        check(local_wifi.submit({id,1,0,LinkPhase::addressed},0),"issued exchange network");
        thm::ModeEvidence local_ev{0,7,true,true};(void)local_modes.observe(local_ev);
        check(local_status.capture(local_ev),"issued exchange status");
        ChallengeClient local_client(issuer,seed,local_entropy.port());
        ChallengeListener local_listener(local_wifi.port(),issuer,local_status.port(),local_modes,5,server_seed);
        check(local_listener.open(9,0),"issued exchange listener");
        // A distinct live owner with identical credentials cannot accept
        // another owner's unsigned issued record.
        PeerProvisionOwner foreign(root,scope);
        check(foreign.install(record,sig,0,0,true),"foreign issuance owner fixture");
        auto foreign_request=foreign.issue_bound_request(ApiOperation::status,0,5,0,true);
        if(!foreign_request)::thm::qualification::test_diagnostic::abort_at();
        {
            LocalClientExchange rejected(local_client);
            check(!local_listener.reserve_issued(*foreign_request,5,0)&&
                  !rejected.begin_issued(local_listener.port(),*foreign_request,110,100)&&
                  local_listener.accept_once(first->token(),5,0)==ChallengeAccept::pending,
                  "foreign issuer record opens no connection and reserves no token");
        }
        for(auto const& req:std::array{*first,*second}){
            LocalIssuedExchange exchange(local_client,local_listener);
            check(!local_listener.reserve_issued(req,6,0)&&exchange.begin(req,5,0,110,100),
                  "paired issued request reserves matching server and client");
            ChallengeTcpResult result{ChallengeTcpProgress::pending,{}};
            for(unsigned i=0;i<200&&result.progress==ChallengeTcpProgress::pending;++i){
                result=exchange.step(0,100);
                if(result.progress==ChallengeTcpProgress::pending)usleep(1000);
            }
            check(result.progress==ChallengeTcpProgress::verified&&result.claim.has_value(),
                  "paired issued request verified over actual TCP");
            check(!exchange.step(0,100).claim&&!local_listener.reserve_issued(req,5,0),
                  "paired result one shot and server operation cannot replay");
        }
        local_listener.stop();
        auto third=issuer.issue_local_request(ApiOperation::stop,1,5,0,true);
        check(third&&third->token.operation==3,"locally approved mock stop issuance");
        auto replacement=record;replacement.credential.generation=2;
        replacement.credential.epoch[0]^=0x55;replacement.credential.stop=false;
        check(issuer.install(replacement,sign_record(scope,replacement),1,0,true),"issuer rotation");
        check(!issuer.issue_local_request(ApiOperation::stop,1,5,0,true),"issuer respects rotated permission");
        auto fresh=issuer.issue_bound_request(ApiOperation::status,0,5,0,true);
        check(fresh&&fresh->token()==first->token(),"new signed generation starts new issuance domain");
        if(!fresh)::thm::qualification::test_diagnostic::abort_at();
        {
            ChallengeClient rotated_client(issuer,seed,local_entropy.port());
            struct CountStatus { ApiModeStatusOwner& source; unsigned reads{}; };
            CountStatus counted{local_status};
            ApiStatusPort status_port{&counted,[](void* p,std::optional<NetworkTick> now) noexcept{
                auto& x=*static_cast<CountStatus*>(p);++x.reads;return x.source.port().current(now);
            }};
            ChallengeListener rotated_listener(local_wifi.port(),issuer,status_port,local_modes,5,server_seed);
            check(rotated_listener.open(9,0),"rotated issued listener");
            LocalClientExchange rejected(rotated_client);
            check(!rotated_listener.reserve_issued(*first,5,0)&&
                  !rejected.begin_issued(rotated_listener.port(),*first,110,100)&&
                  rotated_listener.accept_once(fresh->token(),5,0)==ChallengeAccept::pending,
                  "old unsigned issuance cannot consume fresh numeric token");
            LocalClientExchange exchange(rotated_client);
            check(rotated_listener.reserve_issued(*fresh,5,0)&&
                  exchange.begin_issued(rotated_listener.port(),*fresh,110,100),
                  "fresh bound issuance admitted");
            ChallengeTcpResult result{ChallengeTcpProgress::pending,{}};
            for(unsigned i=0;i<200&&result.progress==ChallengeTcpProgress::pending;++i){
                result=exchange.step(100);
                if(result.progress==ChallengeTcpProgress::pending){
                    (void)rotated_listener.poll_reserved(0);usleep(1000);
                }
            }
            check(result.progress==ChallengeTcpProgress::verified&&result.claim,
                  "fresh generation bound issuance verified");
            // Transition from the explicit fixture path to a runtime that
            // owns the entropy adapter, both endpoints and the service slot.
            rotated_listener.stop();
            LocalIssuedRuntime service(issuer,local_wifi.port(),status_port,local_modes,5,seed,server_seed);
            check(service.open(9,0,100)&&service.poll_idle(0,100)&&!service.active(),
                  "runtime opens and observes idle authority");
            check(!service.begin(ApiOperation::status,0,5,0,110,100,false)&&
                  !service.begin(ApiOperation::stop,1,5,0,110,100,true)&&
                  !service.active()&&service.running(),
                  "runtime refuses missing approval and denied operation");
            check(service.begin(ApiOperation::status,0,5,0,110,100,true)&&
                  !service.begin(ApiOperation::status,0,5,0,110,100,true),
                  "service issues exactly one active exchange");
            result={ChallengeTcpProgress::pending,{}};
            for(unsigned i=0;i<200&&result.progress==ChallengeTcpProgress::pending;++i){
                result=service.step(0,100);
                if(result.progress==ChallengeTcpProgress::pending)usleep(1000);
            }
            check(result.progress==ChallengeTcpProgress::verified&&result.claim&&
                  !service.step(0,100).claim,"service verified reply consumed once");
            // Reuse the service slot for the existing post-send expiry
            // regression, with no new manual issuance or reservation.
            check(service.begin(ApiOperation::status,0,4,0,110,100,true),"paired deadline fixture");
            const auto before=counted.reads;
            auto progress=ChallengeTcpProgress::pending;
            for(unsigned i=0;i<200&&progress==ChallengeTcpProgress::pending&&counted.reads==before;++i){
                progress=service.step(0,100).progress;
                if(counted.reads==before)usleep(1000);
            }
            check(progress==ChallengeTcpProgress::pending&&counted.reads>before&&
                  service.active()&&service.running(),
                  "paired signed response dispatched before client verification");
            check(service.step(4,100).progress==ChallengeTcpProgress::refused&&
                  !service.running()&&!service.active()&&
                  !service.step(4,100).claim&&
                  !service.begin(ApiOperation::status,0,5,4,110,100,true),
                  "runtime post-send expiry suppresses claim and retires both endpoints");
        }
        check(issuer.revoke(2,4,true)&&!issuer.issue_bound_request(ApiOperation::status,0,5,4,true),
              "prior generation revoked");
        {
            // Real native clock and all owners in one explicit local
            // microsecond domain. No sleeps to manufacture elapsed time.
            auto now=platform_monotonic_tick();
            auto expiry=platform_deadline(now,10000000);
            check(now&&expiry&&!platform_deadline(now,0)&&!platform_deadline({},1)&&
                  !platform_deadline(std::numeric_limits<NetworkTick>::max(),1),
                  "platform deadline checked arithmetic");
            if(!now||!expiry)::thm::qualification::test_diagnostic::abort_at();
            auto clocked=record;clocked.credential.expiry=*expiry;
            PeerProvisionOwner clocked_issuer(root,scope);
            StationEventQueue clocked_wifi(10000000);thm::MockModes clocked_modes(7);
            ApiModeStatusOwner clocked_status(clocked_modes,10000000);
            check(clocked_wifi.enqueue(StationEvent::ipv4_ready,now)&&
                  !addressed_identity(clocked_wifi.port().current(now),now)&&
                  clocked_wifi.enqueue(StationEvent::associated,now)&&
                  !addressed_identity(clocked_wifi.port().current(now),now)&&
                  clocked_wifi.enqueue(StationEvent::ipv4_ready,now)&&
                  addressed_identity(clocked_wifi.port().current(now),now)==id&&
                  clocked_issuer.install(clocked,sign_record(scope,clocked),0,now,true),
                  "ordered station events establish platform-clock identity");
            thm::ModeEvidence ev{*now,7,true,true};(void)clocked_modes.observe(ev);
            check(clocked_status.capture(ev),"platform clock status captured");
            struct RuntimeLease {std::uint64_t generation{};unsigned reads{};};
            RuntimeLease lease{};
            EntropyAuthorityPort lease_port{&lease,[](void const* p) noexcept -> std::uint64_t{
                auto& x=*const_cast<RuntimeLease*>(static_cast<RuntimeLease const*>(p));
                ++x.reads;return x.generation;
            }};
            {
                PlatformIssuedRuntime denied(clocked_issuer,clocked_wifi.port(),clocked_status.port(),clocked_modes,
                                             10000000,seed,server_seed,lease_port);
                check(!denied.open_until(*expiry)&&!denied.running()&&lease.reads==1,
                      "configured but absent entropy lease prevents runtime open");
                lease.generation=1;
                check(!denied.open_until(*expiry),"absent lease runtime cannot reopen");
            }
            check(clocked_issuer.current()==clocked&&clocked_issuer.tick(platform_monotonic_tick()),
                  "unopened runtime cleanup preserves shared signed provision");
            PlatformIssuedRuntime idle(clocked_issuer,clocked_wifi.port(),clocked_status.port(),clocked_modes,
                                       10000000,seed,server_seed,lease_port);
            auto tick=platform_monotonic_tick();
            check(tick&&*tick>=*now&&idle.open_until(*expiry)&&idle.poll_idle(),
                  "platform clock runtime opens and observes idle");
            check(!idle.begin_for(ApiOperation::status,0,0,true)&&
                  !idle.begin_for(ApiOperation::status,0,std::numeric_limits<NetworkTick>::max(),true)&&
                  !idle.begin_for(ApiOperation::status,0,1000000,false)&&idle.running()&&!idle.active(),
                  "platform entry refuses invalid duration or missing approval without retiring");
            check(idle.begin_for(ApiOperation::status,0,1000000,true),
                  "platform clock issued operation begins without caller ticks");
            ChallengeTcpResult result{ChallengeTcpProgress::pending,{}};
            for(unsigned i=0;i<200&&result.progress==ChallengeTcpProgress::pending;++i){
                result=idle.step();
                if(result.progress==ChallengeTcpProgress::pending)usleep(1000);
            }
            check(result.progress==ChallengeTcpProgress::verified&&result.claim,
                  "platform clock runtime verifies real TCP response");
            lease.generation=0;
            check(!idle.poll_idle()&&!idle.running()&&!idle.active()&&clocked_issuer.current(),
                  "idle entropy lease loss retires runtime without revoking signed provision");
            lease.generation=2;
            check(!idle.open_until(*expiry)&&!idle.begin_for(ApiOperation::status,0,1000000,true),
                  "retired runtime cannot adopt replacement entropy lease");
            {
                PlatformIssuedRuntime fresh_runtime(clocked_issuer,clocked_wifi.port(),clocked_status.port(),
                    clocked_modes,10000000,seed,server_seed,lease_port);
                check(fresh_runtime.open_until(*expiry)&&fresh_runtime.poll_idle(),
                      "explicit runtime reconstruction binds new lease");
                lease.generation=3;
                check(!fresh_runtime.begin_for(ApiOperation::status,0,1000000,true)&&
                      !fresh_runtime.running()&&!fresh_runtime.active(),
                      "lease replacement before issuance retires runtime");
            }
            // The original operation used number one. Neither failed open
            // nor the lease refusal before begin may issue another number.
            tick=platform_monotonic_tick();
            auto next=clocked_issuer.issue_local_request(ApiOperation::status,0,*expiry,tick,true);
            check(next&&next->token.operation==2,"lease refusal does not consume an operation");
            PlatformIssuedRuntime revoked(clocked_issuer,clocked_wifi.port(),clocked_status.port(),clocked_modes,
                                          10000000,seed,server_seed,lease_port);
            check(revoked.open_until(*expiry),"fresh runtime for signed provision revocation");
            tick=platform_monotonic_tick();
            check(tick&&clocked_issuer.revoke(1,tick,true)&&!revoked.poll_idle()&&
                  !revoked.running()&&!revoked.active()&&!revoked.open_until(*expiry)&&
                  !revoked.begin_for(ApiOperation::status,0,1000000,true)&&
                  !clocked_issuer.issue_bound_request(ApiOperation::status,0,*expiry,tick,true),
                  "idle revocation retires platform-clock runtime");
            // New authority and runtime before real provider loss; a
            // disconnected station must not resurrect from late IP events.
            auto rotated=clocked;rotated.credential.generation=3;
            rotated.credential.epoch[0]^=0x33;
            tick=platform_monotonic_tick();
            check(clocked_issuer.install(rotated,sign_record(scope,rotated),2,tick,true),
                  "station loss fresh signed authority");
            PlatformIssuedRuntime network_loss(clocked_issuer,clocked_wifi.port(),clocked_status.port(),
                clocked_modes,10000000,seed,server_seed,lease_port);
            check(network_loss.open_until(*expiry),"station loss runtime open");
            tick=platform_monotonic_tick();
            check(clocked_wifi.enqueue(StationEvent::disconnected,tick)&&
                  !network_loss.poll_idle()&&!network_loss.running(),
                  "queued station disconnect retires runtime");
            tick=platform_monotonic_tick();
            check(clocked_wifi.enqueue(StationEvent::ipv4_ready,tick)&&
                  !clocked_wifi.port().current(tick),"queued late IP cannot restore lost link");
            tick=platform_monotonic_tick();
            check(clocked_wifi.enqueue(StationEvent::associated,tick)&&
                  clocked_wifi.enqueue(StationEvent::ipv4_ready,tick)&&
                  addressed_identity(clocked_wifi.port().current(tick),tick)==NetworkIdentity{2,1},
                  "queued reassociation creates a new logical identity");
            check(!clocked_wifi.enqueue(StationEvent::stream_lost,tick)&&
                  !clocked_wifi.port().current(tick)&&!clocked_wifi.enqueue(StationEvent::associated,tick),
                  "lost event stream terminally denies network authority");
            // The attributed lane is armed only after externally proven
            // first-connect exclusivity; this is a synthetic event fixture.
            constexpr std::array<std::uint8_t,2> ssid{'T','H'},foreign{'N','O'};
            const WifiSetupRequest trial_request{1,1,20,10};
            {
                StationEventQueue trial_events(20);
                check(trial_events.arm_trial(trial_request,ssid,1)&&
                      trial_events.enqueue_association(ssid,2)&&trial_events.enqueue(StationEvent::ipv4_ready,3)&&
                      !trial_events.trial_evidence(),"raw queued IP cannot publish trial before consumer");
                const auto live=trial_events.port().current(4);
                const auto receipt=trial_events.trial_evidence();
                check(receipt&&receipt->request==trial_request&&receipt->observed_at==3&&
                      addressed_identity(live,4)==receipt->network&&
                      !trial_events.arm_trial(trial_request,ssid,4),
                      "exact historical consumed IP identity, no second arm");
                check(!trial_events.enqueue(StationEvent::disconnected,5)&&
                      !trial_events.trial_evidence()&&!trial_events.port().current(5),
                      "loss immediately retires the single attempt lane");
            }
            for(unsigned kind=0;kind<4;++kind){
                StationEventQueue invalid(20);
                check(invalid.arm_trial(trial_request,ssid,1),"invalid attempt fixture");
                const bool accepted=kind==0?invalid.enqueue_association(foreign,2):
                    kind==1?invalid.enqueue(StationEvent::ipv4_ready,2):
                    kind==2?invalid.enqueue_association(ssid,0):
                            invalid.enqueue_association(ssid,10);
                check(!accepted&&!invalid.trial_evidence()&&!invalid.port().current(10),
                      "foreign SSID, IP without association, old or expired event refuses");
            }
            {
                StationEventQueue pending(20);
                check(pending.enqueue(StationEvent::associated,0)&&
                      !pending.arm_trial(trial_request,ssid,1),
                      "pending old event cannot arm a trial");
            }
            {
                StationEventQueue first(20);
                check(first.start_evidence()==StationStartEvidence::fresh&&
                      first.enqueue(StationEvent::started,0)&&!first.first_start()&&
                      first.start_evidence()==StationStartEvidence::unavailable&&
                      !first.port().current(0)&&first.first_start()==0&&
                      first.start_evidence()==StationStartEvidence::observed&&
                      first.arm_trial(trial_request,ssid,1),
                      "single consumed fresh start is historical first-connect witness");
            }
            {
                StationEventQueue prior(20);
                check(prior.enqueue(StationEvent::associated,0)&&
                      prior.enqueue(StationEvent::disconnected,1)&&!prior.port().current(2)&&
                      prior.start_evidence()==StationStartEvidence::unavailable&&
                      !prior.arm_trial(trial_request,ssid,2),
                      "drained prior association cannot masquerade as first connect");
            }
            {
                StationEventQueue duplicate(20);
                check(duplicate.enqueue(StationEvent::started,0)&&
                      duplicate.enqueue(StationEvent::started,1)&&!duplicate.port().current(1)&&
                      !duplicate.first_start()&&duplicate.start_evidence()==StationStartEvidence::unavailable&&
                      !duplicate.arm_trial(trial_request,ssid,2),
                      "duplicate start prevents first-connect attribution");
            }
            {
                StationEventQueue regressed(20);
                check(!regressed.port().current(4)&&!regressed.arm_trial(trial_request,ssid,3)&&
                      !regressed.enqueue_association(ssid,3)&&!regressed.port().current(5),
                      "old producer tick cannot resurrect queue after newer read");
            }
            {
                StationEventQueue lost_start(20);
                check(!lost_start.enqueue(StationEvent::stream_lost,0)&&
                      lost_start.start_evidence()==StationStartEvidence::unavailable&&
                      !lost_start.first_start(),
                      "lost stream is never an empty startup queue");
            }
            unsigned wakes=0;
            const StationOwnerWake wake{&wakes,[](void* p) noexcept {++*static_cast<unsigned*>(p);}};
            StationEventQueue overflow(20,wake);
            check(overflow.enqueue(StationEvent::associated,0)&&overflow.enqueue(StationEvent::ipv4_ready,0)&&
                  addressed_identity(overflow.port().current(0),0)==id,"queue overflow fixture addressed");
            bool filled=true;
            for(unsigned i=0;i<8;++i)filled=overflow.enqueue(StationEvent::associated,1)&&filled;
            check(filled&&!overflow.enqueue(StationEvent::disconnected,1)&&
                  !overflow.port().current(1)&&!overflow.enqueue(StationEvent::associated,2)&&wakes==12,
                  "full queue lost disconnect retires authority and wakes owner even on refusal");
            // Unknown event values are loss, not ordinary queue entries.
            // A malformed producer must never leave a fresh-start witness.
            for(const bool addressed:{false,true}){
                unsigned invalid_wakes=0;
                StationEventQueue malformed(20,{&invalid_wakes,[](void* p) noexcept {
                    ++*static_cast<unsigned*>(p);
                }});
                if(addressed){
                    check(malformed.enqueue(StationEvent::associated,0)&&
                          malformed.enqueue(StationEvent::ipv4_ready,0)&&
                          addressed_identity(malformed.port().current(0),0)==id,
                          "malformed event fixture initially addressed");
                }
                const auto count=invalid_wakes;
                check(!malformed.enqueue(static_cast<StationEvent>(255),1)&&
                      invalid_wakes==count+1&&!malformed.port().current(1)&&
                      malformed.start_evidence()==StationStartEvidence::unavailable&&
                      !malformed.first_start()&&!malformed.arm_trial(trial_request,ssid,2)&&
                      !malformed.enqueue(StationEvent::associated,2)&&!malformed.trial_evidence(),
                      "unknown event retires fresh or addressed queue and notifies owner");
            }
            {
                StationEventQueue expired_association(2);
                check(expired_association.arm_trial(trial_request,ssid,1)&&
                      expired_association.enqueue_association(ssid,2)&&
                      expired_association.enqueue(StationEvent::ipv4_ready,5),
                      "attributed IP fixture within attempt but after association freshness");
                check(!expired_association.port().current(5)&&
                      !expired_association.trial_evidence()&&
                      !expired_association.enqueue(StationEvent::started,6)&&
                      !expired_association.port().current(6)&&
                      !expired_association.arm_trial(trial_request,ssid,6),
                      "rejected consumed trial transition permanently retires attempt");
            }
            StationEventQueue zero_age(0);
            check(zero_age.start_evidence()==StationStartEvidence::unavailable&&
                  !zero_age.enqueue(StationEvent::started,0)&&!zero_age.first_start()&&
                  !zero_age.arm_trial(trial_request,ssid,1)&&!zero_age.port().current(1),
                  "zero freshness budget cannot produce a startup or trial witness");
            StationEventQueue incomplete_wake(20,{&wakes,nullptr});
            check(!incomplete_wake.wake_valid()&&!incomplete_wake.enqueue(StationEvent::associated,0)&&
                  !incomplete_wake.port().current(0)&&wakes==12,
                  "partial wake port cannot publish network authority");
            StationEventQueue future(20);
            check(future.enqueue(StationEvent::associated,1)&&future.enqueue(StationEvent::ipv4_ready,2)&&
                  !future.port().current(1)&&addressed_identity(future.port().current(2),2)==id,
                  "future queue entry remains pending until its timestamp");
            // Exercise the actual native producer/consumer task handoff.
            // Barriers fix observation boundaries without timing sleeps or
            // relying on a particular scheduler interleaving.
            unsigned handoff_wakes=0;
            StationEventQueue handoff(20,{&handoff_wakes,[](void* p) noexcept {++*static_cast<unsigned*>(p);}});
            std::barrier sync(2);
            bool delivered=false;
            std::thread producer([&]{
                delivered=handoff.enqueue(StationEvent::associated,0)&&
                          handoff.enqueue(StationEvent::ipv4_ready,0);
                sync.arrive_and_wait();
                sync.arrive_and_wait();
                delivered=handoff.enqueue(StationEvent::disconnected,1)&&delivered;
                sync.arrive_and_wait();
            });
            sync.arrive_and_wait();
            const auto initial=addressed_identity(handoff.port().current(0),0);
            sync.arrive_and_wait();
            // The enqueue and this read may overlap. A snapshot preceding
            // the disconnect is legitimate; only the final read is binding.
            (void)handoff.port().current(1);
            sync.arrive_and_wait();
            producer.join();
            check(delivered&&initial==id&&!handoff.port().current(1)&&handoff_wakes==3,
                  "separate producer task signals each queued transition to serialized reader");
        }
    }
    // A local signed service uses one real monotonic epoch. A provider
    // returning its valid ORIGINAL tick after a slow callback must not
    // allow a late admission, pending turn or verified claim to escape.
    // Each pair has a timely control and an actual elapsed-time witness.
    for(unsigned phase=0;phase<5;++phase)for(unsigned late=0;late<2;++late){
        constexpr NetworkTick budget=500000;
        const auto now=platform_monotonic_tick();
        const auto grant_expiry=platform_deadline(now,10000000);
        if(!now||!grant_expiry)::thm::qualification::test_diagnostic::abort_at();
        auto grant=record;grant.credential.expiry=*grant_expiry;
        PeerProvisionOwner issuer(root,scope);
        NetworkStatusOwner wifi(10000000);thm::MockModes modes(7);
        ApiModeStatusOwner status(modes,10000000);
        struct CompletionProbe {
            NetworkStatusOwner& network;
            ApiModeStatusOwner& status;
            unsigned reads{},status_reads{};
            bool armed{},expired{},valid_receipt{};
        } probe{wifi,status};
        NetworkStatusPort network_port{&probe,[](void* p,std::optional<NetworkTick> tick) noexcept {
            auto& x=*static_cast<CompletionProbe*>(p);++x.reads;
            const bool delay=std::exchange(x.armed,false);
            if(delay&&tick){
                std::this_thread::sleep_for(std::chrono::microseconds(510000));
                const auto after=platform_monotonic_tick();
                x.expired=after&&*after>=*tick+500000;
            }
            const auto receipt=x.network.current(tick);
            if(delay)x.valid_receipt=addressed_identity(receipt,tick)==NetworkIdentity{1,1};
            return receipt;
        }};
        ApiStatusPort status_port{&probe,[](void* p,std::optional<NetworkTick> tick) noexcept {
            auto& x=*static_cast<CompletionProbe*>(p);++x.status_reads;
            return x.status.port().current(tick);
        }};
        thm::ModeEvidence ev{*now,7,true,true};(void)modes.observe(ev);
        check(issuer.install(grant,sign_record(scope,grant),0,now,true)&&
              wifi.submit({id,1,*now,LinkPhase::addressed},now)&&status.capture(ev),
              "signed service completion deadline fixture");
        PlatformIssuedRuntime runtime(issuer,network_port,status_port,modes,10000000,seed,server_seed);
        auto cutoff=platform_deadline(platform_monotonic_tick(),(phase==0||phase==2)?budget:5000000);
        if(!cutoff)::thm::qualification::test_diagnostic::abort_at();
        bool accepted=false;
        ChallengeTcpResult result{};
        if(phase==0){
            probe.armed=late!=0;accepted=runtime.open_until(*cutoff);
        }else{
            if(!runtime.open_until(*cutoff))::thm::qualification::test_diagnostic::abort_at();
            if(phase==1){
                probe.armed=late!=0;accepted=runtime.begin_for(ApiOperation::status,0,budget,true);
            }else if(phase==2){
                probe.armed=late!=0;accepted=runtime.poll_idle();
            }else{
                if(!runtime.begin_for(ApiOperation::status,0,budget,true))::thm::qualification::test_diagnostic::abort_at();
                cutoff=runtime.cleanup_deadline();if(!cutoff)::thm::qualification::test_diagnostic::abort_at();
                if(phase==4){
                    // Wait for the server's actual status dispatch and
                    // signed send, then consume the reply data before
                    // the final EOF/verification owner turn.
                    for(unsigned i=0;i<200&&!probe.status_reads;++i){
                        if(runtime.step().progress!=ChallengeTcpProgress::pending)::thm::qualification::test_diagnostic::abort_at();
                        if(!probe.status_reads)usleep(1000);
                    }
                    if(!probe.status_reads||runtime.step().progress!=ChallengeTcpProgress::pending)
                        ::thm::qualification::test_diagnostic::abort_at();
                }
                probe.armed=late!=0;
                result=runtime.step();
                accepted=result.progress==(phase==3?ChallengeTcpProgress::pending:ChallengeTcpProgress::verified)
                    &&(result.claim.has_value()==(phase==4));
            }
        }
        const auto after=platform_monotonic_tick();
        // Acceptance in the control is exact (including a verified claim
        // for EOF); no claim or active listener survives an elapsed budget.
        check(accepted==!late&&(!late||(probe.expired&&probe.valid_receipt&&after&&
              (phase==1||*after>=*cutoff)&&result.progress==ChallengeTcpProgress::refused&&!result.claim)),
              "signed service refuses late platform completion with valid original receipt");
        check(runtime.running()==!late&&runtime.active()==(!late&&(phase==1||phase==3))&&
              (late?(!runtime.cleanup_deadline()&&!runtime.open_until(*grant_expiry)&&
                     !runtime.begin_for(ApiOperation::status,0,budget,true)&&!runtime.step().claim):
                    runtime.cleanup_deadline().has_value())&&issuer.current()==grant&&
              addressed_identity(wifi.current(after),after)==id,
              "late service completion retires endpoints without revoking grant or shared network");
    }
    // The raw issued composition exposes separate platform budgets. A live
    // server revalidation after the client transport finalized must fit BOTH.
    for(bool final_reply:{false,true})for(bool client_first:{false,true})for(bool late:{false,true}){
        const auto now=platform_monotonic_tick();
        const auto short_deadline=platform_deadline(now,1000000),long_deadline=platform_deadline(now,5000000);
        if(!now||!short_deadline||!long_deadline)::thm::qualification::test_diagnostic::abort_at();
        const auto server_deadline=client_first?*long_deadline:*short_deadline;
        const auto client_deadline=client_first?*short_deadline:*long_deadline;
        auto grant=record;grant.credential.expiry=*long_deadline;
        PeerProvisionOwner issuer(root,scope);NetworkStatusOwner wifi(5000000);
        thm::MockModes modes(7);ApiModeStatusOwner status(modes,5000000);
        struct Gate{NetworkStatusOwner& wifi;ApiModeStatusOwner& status;NetworkTick cutoff;
            unsigned reads{},status_reads{};bool armed{},late{},valid{},expired{};};
        Gate gate{wifi,status,*short_deadline,0,0,false,late,false,false};
        NetworkStatusPort network{&gate,[](void* p,std::optional<NetworkTick> tick) noexcept{
            auto& g=*static_cast<Gate*>(p);++g.reads;
            const bool armed=std::exchange(g.armed,false);
            if(armed&&g.late){
                const auto before=platform_monotonic_tick();
                if(before&&*before<g.cutoff)
                    std::this_thread::sleep_for(std::chrono::microseconds(g.cutoff-*before+10000));
            }
            const auto receipt=g.wifi.current(tick);
            if(armed){
                const auto after=platform_monotonic_tick();
                g.valid=addressed_identity(receipt,tick)==NetworkIdentity{1,1};g.expired=after&&*after>=g.cutoff;
            }
            return receipt;
        }};
        ApiStatusPort status_port{&gate,[](void* p,std::optional<NetworkTick> tick) noexcept{
            auto& g=*static_cast<Gate*>(p);++g.status_reads;return g.status.port().current(tick);
        }};
        thm::ModeEvidence ev{*now,7,true,true};const auto ready=modes.observe(ev);
        if(!issuer.install(grant,sign_record(scope,grant),0,now,true)||
           !wifi.submit({id,1,*now,LinkPhase::addressed},now)||
           modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,*long_deadline},ev)!=thm::ModeResult::admitted_mock||
           !status.capture(ev))::thm::qualification::test_diagnostic::abort_at();
        const auto mode_generation=modes.view().generation;
        PlatformEntropy entropy;
        ChallengeClient client(issuer,seed,entropy.port());
        ChallengeListener listener(network,issuer,status_port,modes,5000000,server_seed,ChallengeClock::platform);
        if(!listener.open(*long_deadline,platform_monotonic_tick()))::thm::qualification::test_diagnostic::abort_at();
        auto issued=issuer.issue_bound_request(ApiOperation::status,0,server_deadline,platform_monotonic_tick(),true);
        LocalIssuedExchange exchange(client,listener,ChallengeClock::platform);
        if(!issued||!exchange.begin(*issued,server_deadline,platform_monotonic_tick(),
                                    client_deadline,platform_monotonic_tick()))::thm::qualification::test_diagnostic::abort_at();
        const auto step=[&](){const auto tick=platform_monotonic_tick();return exchange.step(tick,tick);};
        for(unsigned i=0;i<200&&!gate.status_reads;++i){
            if(step().progress!=ChallengeTcpProgress::pending)::thm::qualification::test_diagnostic::abort_at();
            if(!gate.status_reads)usleep(1000);
        }
        if(!gate.status_reads||(final_reply&&step().progress!=ChallengeTcpProgress::pending))::thm::qualification::test_diagnostic::abort_at();
        gate.armed=true;const auto reads=gate.reads;
        const auto result=step();
        check(!gate.armed&&gate.valid&&gate.expired==late&&gate.reads==reads+1,
              "actual final server receipt consumed the selected original endpoint budget");
        check(result.progress==(late?ChallengeTcpProgress::refused:final_reply?
              ChallengeTcpProgress::verified:ChallengeTcpProgress::pending)&&
              result.claim.has_value()==(!late&&final_reply),"raw paired completion obeys both original platform deadlines");
        const auto terminal=!late&&!final_reply?step():result;
        check(terminal.progress==(late?ChallengeTcpProgress::refused:ChallengeTcpProgress::verified)&&
              terminal.claim.has_value()==!late,"timely pending advances once to verified; late path remains terminal");
        const auto after=platform_monotonic_tick();
        check((listener.port()!=0)==!late&&!exchange.step(after,after).claim,
              "late pair retires listener; no second completion");
        check(issuer.current()==grant&&addressed_identity(wifi.current(after),after)==id&&
              !listener.reserve_issued(*issued,server_deadline,after),
              "late paired completion retains grant and network; no token replay");
        check(!modes.view().stop_asserted()&&modes.view().generation==mode_generation,
              "read-only STATUS preserves explicitly admitted mock intent and generation");
        std::printf("THERMION_SIGNED_PAIR_COMPLETION_CUTOFF final=%d client_first=%d late=%d valid=%d expired=%d refused=%d claim=%d listener=%d terminal=%d\n",
                    final_reply,client_first,late,gate.valid,gate.expired,result.progress==ChallengeTcpProgress::refused,result.claim.has_value(),listener.port()!=0,terminal.progress==ChallengeTcpProgress::verified);
        listener.stop();
    }
    {
        // A trusted issuance fixes intent, not just the operation number.
        // Sign deliberately different but structurally valid requests using
        // the raw qualification client to exercise server-side enforcement.
        PeerProvisionOwner authority(root,scope);
        NetworkStatusOwner local_wifi(20);thm::MockModes local_modes(7);
        ApiModeStatusOwner local_status(local_modes,3);PlatformEntropy local_entropy;
        check(authority.install(record,sig,0,0,true)&&
              local_wifi.submit({id,1,0,LinkPhase::addressed},0),"issued intent fixture");
        thm::ModeEvidence ev{0,7,true,true};
        auto ready=local_modes.observe(ev);
        check(local_modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==
              thm::ModeResult::admitted_mock&&local_status.capture(ev),"issued intent mock mode ready");
        const auto generation=local_modes.view().generation;
        struct CountStatus {ApiModeStatusOwner& source;unsigned reads{};};
        CountStatus counted{local_status};
        ApiStatusPort status_port{&counted,[](void* p,std::optional<NetworkTick> now) noexcept{
            auto& x=*static_cast<CountStatus*>(p);++x.reads;return x.source.port().current(now);
        }};
        ChallengeClient client(authority,seed,local_entropy.port());
        ChallengeListener listener(local_wifi.port(),authority,status_port,local_modes,5,server_seed);
        check(listener.open(9,0),"issued intent listener");
        if(!listener.port())::thm::qualification::test_diagnostic::abort_at();
        const auto pump=[&](){
            auto result=ChallengeTcpProgress::pending;
            for(unsigned i=0;i<200&&result==ChallengeTcpProgress::pending;++i){
                result=listener.poll_reserved(0).progress;
                if(result==ChallengeTcpProgress::pending)usleep(1000);
            }
            return result;
        };
        for(unsigned scenario=0;scenario<4;++scenario){
            const auto op=(scenario==1||scenario==2)?ApiOperation::stop:ApiOperation::status;
            const auto mode=op==ApiOperation::stop?generation:0;
            auto issued=authority.issue_bound_request(op,mode,5,0,true);
            check(issued.has_value(),"intent issued");
            if(!issued)::thm::qualification::test_diagnostic::abort_at();
            ApiRequest altered{issued->token(),op,mode,5};
            if(scenario==0){altered.operation=ApiOperation::stop;altered.mode_generation=generation;}
            if(scenario==1){altered.operation=ApiOperation::status;altered.mode_generation=0;}
            if(scenario==2)++altered.mode_generation;
            if(scenario==3)altered.expiry=4;
            check(listener.reserve_issued(*issued,5,0),"original intent reserved");
            auto wire=client.begin(altered,110,100);
            check(wire.has_value(),"altered intent validly signed by raw fixture");
            if(!wire)::thm::qualification::test_diagnostic::abort_at();
            LocalClient peer(listener.port());
            check(peer.write(std::string_view(reinterpret_cast<char const*>(wire->data()),wire->size())),
                  "altered intent sent over TCP");
            const auto reads=counted.reads;
            check(pump()==ChallengeTcpProgress::refused&&peer.closed_without_data()&&
                  counted.reads==reads&&local_modes.view().generation==generation,
                  "signed intent mismatch refused before ingress or mock mode change");
            check(client.cancel(100)&&!listener.reserve_issued(*issued,5,0),
                  "mismatched accepted operation stays consumed");
        }
        auto fresh=authority.issue_bound_request(ApiOperation::status,0,5,0,true);
        if(!fresh)::thm::qualification::test_diagnostic::abort_at();
        LocalClientExchange exchange(client);
        check(listener.reserve_issued(*fresh,5,0)&&exchange.begin_issued(listener.port(),*fresh,110,100),
              "fresh exact intent after mismatches");
        ChallengeTcpResult result{ChallengeTcpProgress::pending,{}};
        for(unsigned i=0;i<200&&result.progress==ChallengeTcpProgress::pending;++i){
            result=exchange.step(100);
            if(result.progress==ChallengeTcpProgress::pending){
                (void)listener.poll_reserved(0);usleep(1000);
            }
        }
        check(result.progress==ChallengeTcpProgress::verified&&result.claim&&
              result.claim->claim().claim==ClaimedReply::status,"exact issued intent verified");
    }
    {
        // Independent authority and clocks: abandon one accepted operation
        // and supersede another while two listeners have active sockets.
        PeerProvisionOwner authority(root,scope);
        NetworkStatusOwner local_wifi(20);thm::MockModes local_modes(7);
        ApiModeStatusOwner local_status(local_modes,3);PlatformEntropy local_entropy;
        check(authority.install(record,sig,0,0,true)&&
              local_wifi.submit({id,1,0,LinkPhase::addressed},0),"accepted operation fixture");
        thm::ModeEvidence ev{0,7,true,true};(void)local_modes.observe(ev);
        check(local_status.capture(ev),"accepted operation status fixture");
        ChallengeClient client(authority,seed,local_entropy.port());
        auto first=authority.issue_local_request(ApiOperation::status,0,5,0,true);
        check(first.has_value(),"accepted abandon request issued");
        if(!first)::thm::qualification::test_diagnostic::abort_at();
        auto first_wire=client.begin(*first,110,100);
        check(first_wire.has_value()&&client.cancel(100),"accepted abandon request signed");
        if(!first_wire)::thm::qualification::test_diagnostic::abort_at();
        {
            ChallengeListener abandoned(local_wifi.port(),authority,local_status.port(),local_modes,5,server_seed);
            check(abandoned.open(9,0)&&abandoned.reserve(first->token,5,0)&&
                  abandoned.poll_reserved(0).progress==ChallengeTcpProgress::pending,
                  "empty poll leaves reservation available for actual accept");
            if(!abandoned.port())::thm::qualification::test_diagnostic::abort_at();
            LocalClient peer(abandoned.port());
            check(abandoned.poll_reserved(0).progress==ChallengeTcpProgress::pending,"reserved socket accepted");
            // Another listener must refuse the token before the first
            // connection has sent any bytes, not just after dispatch.
            ChallengeListener parallel(local_wifi.port(),authority,local_status.port(),local_modes,5,server_seed);
            check(parallel.open(9,0)&&!parallel.reserve(first->token,5,0)&&
                  parallel.accept_once(first->token,5,0)==ChallengeAccept::rejected,
                  "parallel listener refuses already accepted operation");
            abandoned.stop();
            check(peer.closed_without_data(),"abandoned accepted socket closes without response");
        }
        {
            ChallengeListener recreated(local_wifi.port(),authority,local_status.port(),local_modes,5,server_seed);
            SignedReplyServer direct(local_wifi.port(),authority,local_status.port(),local_modes,5,server_seed);
            check(recreated.open(9,0)&&!recreated.reserve(first->token,5,0)&&
                  !direct.handle_wire(first->token,*first_wire,true,0),
                  "accepted undispatched operation cannot replay after recreation");
        }
        auto second=authority.issue_local_request(ApiOperation::status,0,5,0,true);
        auto third=authority.issue_local_request(ApiOperation::status,0,5,0,true);
        if(!second||!third)::thm::qualification::test_diagnostic::abort_at();
        auto second_wire=client.begin(*second,110,100);
        check(second_wire.has_value()&&client.cancel(100),"older overlapping request signed");
        auto third_wire=client.begin(*third,110,100);
        check(third_wire.has_value(),"newer overlapping request signed");
        if(!second_wire||!third_wire)::thm::qualification::test_diagnostic::abort_at();
        ChallengeListener older(local_wifi.port(),authority,local_status.port(),local_modes,5,server_seed);
        ChallengeListener newer(local_wifi.port(),authority,local_status.port(),local_modes,5,server_seed);
        check(older.open(9,0)&&newer.open(9,0),"two independent listeners open");
        if(!older.port()||!newer.port())::thm::qualification::test_diagnostic::abort_at();
        LocalClient old_peer(older.port());LocalClient new_peer(newer.port());
        check(older.accept_once(second->token,5,0)==ChallengeAccept::accepted&&
              newer.accept_once(third->token,5,0)==ChallengeAccept::accepted,"new accept supersedes previous grant");
        const auto bytes=[](ChallengeRequestBytes const& x){
            return std::string_view(reinterpret_cast<char const*>(x.data()),x.size());
        };
        check(old_peer.write(bytes(*second_wire))&&new_peer.write(bytes(*third_wire)),"overlapping frames sent");
        auto pump=[](ChallengeListener& listener){
            auto result=ChallengeTcpProgress::pending;
            for(unsigned i=0;i<200&&result==ChallengeTcpProgress::pending;++i){
                result=listener.step(0).progress;
                if(result==ChallengeTcpProgress::pending)usleep(1000);
            }
            return result;
        };
        check(pump(older)==ChallengeTcpProgress::refused&&old_peer.closed_without_data(),
              "superseded accept grant cannot dispatch");
        check(pump(newer)==ChallengeTcpProgress::sent,"current accept grant dispatches once");
        auto response=new_peer.read();
        check(client.finish(std::span(reinterpret_cast<std::uint8_t const*>(response.data()),response.size()),true,101).has_value(),
              "current accepted signed reply verified");
        check(!newer.reserve(third->token,5,0),"successful grant cannot be reused");
        // Trusted raw callers can assign a higher number independently.
        // The issuer must advance past both shared role watermarks.
        auto manual=*third;manual.token.operation=10;
        check(client.begin(manual,110,101).has_value()&&client.cancel(101),
              "externally assigned client operation consumed");
        auto after_client=authority.issue_local_request(ApiOperation::status,0,5,0,true);
        check(after_client&&after_client->token.operation==11,"issuer advances past client watermark");
        manual.token.operation=20;
        LocalClient abandoned_peer(newer.port());
        check(newer.accept_once(manual.token,5,0)==ChallengeAccept::accepted,
              "externally assigned server operation consumed at accept");
        newer.stop();
        check(abandoned_peer.closed_without_data(),"externally assigned accepted socket abandoned");
        auto after_server=authority.issue_local_request(ApiOperation::status,0,5,0,true);
        check(after_server&&after_server->token.operation==21,"issuer advances past server watermark");
        ChallengeListener exhausted(local_wifi.port(),authority,local_status.port(),local_modes,5,server_seed);
        check(exhausted.open(9,0),"issuer exhaustion listener");
        if(!exhausted.port())::thm::qualification::test_diagnostic::abort_at();
        LocalClient final_peer(exhausted.port());
        manual.token.operation=std::numeric_limits<std::uint64_t>::max();
        check(exhausted.accept_once(manual.token,5,0)==ChallengeAccept::accepted,
              "maximum externally assigned operation consumed");
        check(!authority.issue_local_request(ApiOperation::status,0,5,0,true)&&
              !authority.issue_local_request(ApiOperation::stop,1,5,0,true),
              "issuer exhaustion refuses wraparound");
        exhausted.stop();
    }
    {
        // A newer accepted operation can supersede a signer during an
        // external status callback, not only before dispatch begins.
        PeerProvisionOwner authority(root,scope);
        NetworkStatusOwner local_wifi(20);thm::MockModes local_modes(7);
        ApiModeStatusOwner local_status(local_modes,3);PlatformEntropy local_entropy;
        check(authority.install(record,sig,0,0,true)&&
              local_wifi.submit({id,1,0,LinkPhase::addressed},0),"callback supersession fixture");
        thm::ModeEvidence ev{0,7,true,true};(void)local_modes.observe(ev);
        check(local_status.capture(ev),"callback supersession status");
        auto first=authority.issue_local_request(ApiOperation::status,0,5,0,true);
        auto second=authority.issue_local_request(ApiOperation::status,0,5,0,true);
        if(!first||!second)::thm::qualification::test_diagnostic::abort_at();
        ChallengeListener newer(local_wifi.port(),authority,local_status.port(),local_modes,5,server_seed);
        check(newer.open(9,0),"callback supersession listener");
        if(!newer.port())::thm::qualification::test_diagnostic::abort_at();
        LocalClient peer(newer.port());
        struct Context {
            ApiModeStatusOwner& status;
            ChallengeListener& newer;
            SessionToken token;
            bool attempted{},accepted{};
        } ctx{local_status,newer,second->token};
        ApiStatusPort callback{&ctx,[](void* p,std::optional<NetworkTick> now) noexcept{
            auto& x=*static_cast<Context*>(p);
            if(!x.attempted){
                x.attempted=true;
                x.accepted=x.newer.accept_once(x.token,5,now)==ChallengeAccept::accepted;
            }
            return x.status.port().current(now);
        }};
        SignedReplyServer older(local_wifi.port(),authority,callback,local_modes,5,server_seed);
        ChallengeClient client(authority,seed,local_entropy.port());
        auto wire=client.begin(*first,110,100);
        check(wire.has_value(),"older request signed for callback supersession");
        if(!wire)::thm::qualification::test_diagnostic::abort_at();
        check(!older.handle_wire(first->token,*wire,true,0)&&ctx.attempted&&ctx.accepted&&older.public_key()==pin,
              "new acceptance during status callback suppresses older signed reply");
        check(client.cancel(100),"superseded client reservation canceled");
        auto next=client.begin(*second,110,100);
        check(next.has_value(),"new accepted operation signed");
        if(!next)::thm::qualification::test_diagnostic::abort_at();
        check(peer.write(std::string_view(reinterpret_cast<char const*>(next->data()),next->size())),
              "new accepted operation frame sent");
        auto progress=ChallengeTcpProgress::pending;
        for(unsigned i=0;i<200&&progress==ChallengeTcpProgress::pending;++i){
            progress=newer.step(0).progress;
            if(progress==ChallengeTcpProgress::pending)usleep(1000);
        }
        check(progress==ChallengeTcpProgress::sent,"new accepted operation still dispatches");
        auto response=peer.read();
        check(client.finish(std::span(reinterpret_cast<std::uint8_t const*>(response.data()),response.size()),true,101).has_value(),
              "new accepted operation reply verified after callback supersession");
    }
    {
        // Measure the last pre-STOP provider call on a healthy signed
        // exchange, then mutate the local mode or supersede the accepted
        // operation at that precise boundary on independent fresh owners.
        unsigned final_pre_stop=0;
        for(unsigned scenario=0;scenario<3;++scenario){
            PeerProvisionOwner authority(root,scope);
            NetworkStatusOwner wifi(20);thm::MockModes modes(7);
            ApiModeStatusOwner status(modes,3);PlatformEntropy entropy;
            const thm::ModeEvidence ev{0,7,true,true};
            check(authority.install(record,sig,0,0,true)&&
                  wifi.submit({id,1,0,LinkPhase::addressed},0),"STOP boundary fixture");
            auto ready=modes.observe(ev);
            check(modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,ready.generation,1,9},ev)==
                  thm::ModeResult::admitted_mock&&status.capture(ev),"STOP boundary running mode");
            auto generation=modes.view().generation;
            auto first=authority.issue_local_request(ApiOperation::stop,generation,5,0,true);
            auto second=authority.issue_local_request(ApiOperation::status,0,5,0,true);
            if(!first||!second)::thm::qualification::test_diagnostic::abort_at();
            ChallengeListener newer(wifi.port(),authority,status.port(),modes,5,server_seed);
            check(newer.open(9,0),"STOP boundary parallel listener");
            if(!newer.port())::thm::qualification::test_diagnostic::abort_at();
            LocalClient peer(newer.port());
            struct Context {
                NetworkStatusPort source;
                thm::MockModes& modes;
                thm::ModeEvidence const& evidence;
                ChallengeListener& newer;
                SessionToken token;
                unsigned scenario,trigger,reads{},pre_stop{};
                bool changed{},accepted{};
                std::uint64_t replacement_generation{};
            } ctx{wifi.port(),modes,ev,newer,second->token,scenario,final_pre_stop};
            NetworkStatusPort network{&ctx,[](void* p,std::optional<NetworkTick> now) noexcept{
                auto& x=*static_cast<Context*>(p);
                ++x.reads;
                if(!x.modes.view().stop_asserted())x.pre_stop=x.reads;
                if(x.reads==x.trigger){
                    if(x.scenario==1){
                        // A local stop then a new local mode; the old signed
                        // generation must not be applied to this new mode.
                        x.modes.stop();
                        auto v=x.modes.view();
                        x.changed=x.modes.submit({thm::MockIntent::user_fan,thm::MockSource::local,
                            v.generation,1,9},x.evidence)==thm::ModeResult::admitted_mock;
                        x.replacement_generation=x.modes.view().generation;
                    }else if(x.scenario==2){
                        x.accepted=x.newer.accept_once(x.token,5,now)==ChallengeAccept::accepted;
                    }
                }
                return x.source.current(now);
            }};
            SignedReplyServer server(network,authority,status.port(),modes,5,server_seed);
            ChallengeClient client(authority,seed,entropy.port());
            auto wire=client.begin(*first,110,100);
            check(wire.has_value(),"STOP boundary signed request");
            if(!wire)::thm::qualification::test_diagnostic::abort_at();
            auto reply=server.handle_wire(first->token,*wire,true,0);
            if(scenario==0){
                final_pre_stop=ctx.pre_stop;
                check(final_pre_stop>0&&reply&&modes.view().stop_asserted(),
                      "healthy STOP identifies final pre-action callback");
                if(reply)check(client.finish(std::span(reply->bytes).first(reply->size),true,101).has_value(),
                               "healthy STOP signed reply verified");
            }else if(scenario==1){
                check(ctx.changed&&!reply&&!modes.view().stop_asserted()&&
                      modes.view().generation==ctx.replacement_generation&&ctx.replacement_generation!=generation,
                      "final network callback mode replacement refuses stale signed STOP");
                check(client.cancel(100),"stale STOP client reservation cleared");
            }else{
                check(ctx.accepted&&!reply&&!modes.view().stop_asserted()&&
                      modes.view().generation==generation,
                      "final network callback supersession refuses old signed STOP");
                check(client.cancel(100),"superseded STOP client reservation cleared");
                auto next=client.begin(*second,110,100);
                check(next.has_value(),"superseding status signed");
                if(!next)::thm::qualification::test_diagnostic::abort_at();
                check(peer.write(std::string_view(reinterpret_cast<char const*>(next->data()),next->size())),
                      "superseding status sent");
                auto progress=ChallengeTcpProgress::pending;
                for(unsigned i=0;i<200&&progress==ChallengeTcpProgress::pending;++i){
                    progress=newer.step(0).progress;
                    if(progress==ChallengeTcpProgress::pending)usleep(1000);
                }
                check(progress==ChallengeTcpProgress::sent,"superseding status dispatched");
                auto response=peer.read();
                check(client.finish(std::span(reinterpret_cast<std::uint8_t const*>(response.data()),response.size()),true,101).has_value(),
                      "superseding status verified");
            }
        }
    }
    {
        // Shared client signing supersession, both during a provider
        // callback and while a valid older response is outstanding.
        PeerProvisionOwner authority(root,scope);
        NetworkStatusOwner wifi(20);thm::MockModes modes(7);
        ApiModeStatusOwner status(modes,3);PlatformEntropy entropy;
        check(authority.install(record,sig,0,0,true)&&
              wifi.submit({id,1,0,LinkPhase::addressed},0),"client supersession fixture");
        thm::ModeEvidence ev{0,7,true,true};(void)modes.observe(ev);
        check(status.capture(ev),"client supersession status");
        auto first=authority.issue_local_request(ApiOperation::status,0,5,0,true);
        auto second=authority.issue_local_request(ApiOperation::status,0,5,0,true);
        if(!first||!second)::thm::qualification::test_diagnostic::abort_at();
        ChallengeClient newer(authority,seed,entropy.port());
        struct Context {
            ChallengeClient& newer;
            ApiRequest request;
            std::optional<ChallengeRequestBytes> wire{};
            unsigned calls{};
        } ctx{newer,*second};
        ChallengeEntropyPort callback{&ctx,[](void* p,ChallengeEntropy& out) noexcept{
            auto& x=*static_cast<Context*>(p);
            ++x.calls;
            out.fill(static_cast<std::uint8_t>(x.calls));
            if(x.calls==1)x.wire=x.newer.begin(x.request,110,100);
            return true;
        }};
        ChallengeClient older(authority,seed,callback);
        SignedReplyServer server(wifi.port(),authority,status.port(),modes,5,server_seed);
        check(!older.begin(*first,110,100)&&ctx.calls==1&&ctx.wire&&
              !older.awaiting(100)&&newer.awaiting(100),
              "entropy callback supersedes older signing without publishing wire");
        check(!older.begin(*first,110,100)&&ctx.calls==1,"superseded signing cannot retry");
        if(!ctx.wire)::thm::qualification::test_diagnostic::abort_at();
        auto reply=server.handle_wire(second->token,*ctx.wire,true,0);
        check(reply&&newer.finish(std::span(reply->bytes).first(reply->size),true,101),
              "newer callback signing reply verified");
        auto third=authority.issue_local_request(ApiOperation::status,0,5,0,true);
        auto fourth=authority.issue_local_request(ApiOperation::status,0,5,0,true);
        if(!third||!fourth)::thm::qualification::test_diagnostic::abort_at();
        auto older_wire=older.begin(*third,110,101);
        check(older_wire.has_value(),"older peer remains usable for fresh operation");
        if(!older_wire)::thm::qualification::test_diagnostic::abort_at();
        auto old_reply=server.handle_wire(third->token,*older_wire,true,0);
        check(old_reply.has_value(),"valid older signed response captured");
        if(!old_reply)::thm::qualification::test_diagnostic::abort_at();
        auto newer_wire=newer.begin(*fourth,110,101);
        check(newer_wire.has_value(),"newer signing supersedes pending older response");
        if(!newer_wire)::thm::qualification::test_diagnostic::abort_at();
        check(!older.finish(std::span(old_reply->bytes).first(old_reply->size),true,102)&&
              !older.awaiting(102)&&!older.cancel(102),
              "superseded pending client cannot publish even valid older response");
        reply=server.handle_wire(fourth->token,*newer_wire,true,0);
        check(reply&&newer.finish(std::span(reply->bytes).first(reply->size),true,102),
              "current client response verified after pending supersession");
    }
    PeerProvisionOwner owner(root,scope);
    check(!owner.install(record,sig,0,0,false)&&!owner.current(),"local approval required");
    auto other_scope=scope;other_scope[0]^=1;
    PeerProvisionOwner wrong_scope(root,other_scope);
    check(!wrong_scope.install(record,sig,0,0,true),"deployment scope bound");
    auto changed=record;changed.credential.stop=false;
    check(!owner.install(changed,sig,0,0,true),"permission mutation denied");
    changed=record;changed.credential.session=2;
    check(!owner.install(changed,sig,0,0,true),"session mutation denied");
    changed=record;changed.server_pin=root;
    check(!owner.install(changed,sign_record(scope,changed),0,0,true),"root reuse denied even if signed");
    changed=record;changed.server_pin=key;
    check(!owner.install(changed,sign_record(scope,changed),0,0,true),"peer key separation");
    changed=record;changed.server_pin={};
    check(!owner.install(changed,sign_record(scope,changed),0,0,true),"invalid pin denied");
    for(std::size_t i=0;i<sig.size();++i){
        auto bad=sig;bad[i]^=1;
        check(!owner.install(record,bad,0,0,true),"provision signature mutation");
    }
    check(!owner.install(record,sig,1,0,true)&&owner.install(record,sig,0,0,true),"exact generation install");
    check(owner.current()==record&&owner.port().current()==record.credential,"atomic public pair and credential view");
    check(!owner.install(record,sig,0,0,true),"same generation replay denied");
    NetworkStatusOwner wifi(20);thm::MockModes modes(7);ApiModeStatusOwner status(modes,3);
    check(wifi.submit({id,1,0,LinkPhase::addressed},0),"provision integration network");
    thm::ModeEvidence ev{0,7,true,true};(void)modes.observe(ev);check(status.capture(ev),"provision integration status");
    PlatformEntropy entropy;
    SignedReplyServer server(wifi.port(),owner,status.port(),modes,5,server_seed);
    ChallengeClient client(owner,seed,entropy.port());
    SessionToken token{L::http,id,1,1};
    {
        // A valid but unrelated private key must never activate a server
        // or open a listener under the signed peer pair.
        SignedReplyServer wrong(wifi.port(),owner,status.port(),modes,5,authority_seed);
        check(!wrong.public_key()&&!wrong.handle_wire(token,{},false,0),"provisioned server rejects unrelated seed");
        ChallengeListener wrong_listener(wifi.port(),owner,status.port(),modes,5,authority_seed);
        check(!wrong_listener.open(9,0)&&!wrong_listener.port(),"provisioned listener rejects unrelated seed");
        ChallengeClient wrong_client(owner,server_seed,entropy.port());
        check(!wrong_client.begin({token,ApiOperation::status,0,5},110,100),"provisioned client rejects unrelated seed");
        PeerProvisionOwner empty(root,scope);
        SignedReplyServer missing_server(wifi.port(),empty,status.port(),modes,5,server_seed);
        ChallengeClient missing_client(empty,seed,entropy.port());
        ChallengeListener missing_listener(wifi.port(),empty,status.port(),modes,5,server_seed);
        check(!missing_server.public_key()&&!missing_client.begin({token,ApiOperation::status,0,5},110,100)&&
              !missing_listener.open(9,0),"missing signed provision denies all constructors");
        ChallengeListener listener(wifi.port(),owner,status.port(),modes,5,server_seed);
        check(listener.open(9,0)&&listener.port(),"signed pair allows loopback listener");
        if(!listener.port())::thm::qualification::test_diagnostic::abort_at();
        LocalClient peer(listener.port());auto fd=peer.fd;peer.fd=-1;
        ChallengeClient loop_client(owner,seed,entropy.port());ChallengeTcp tcp(loop_client);
        check(listener.accept_once(token,5,0)==ChallengeAccept::accepted&&
              tcp.begin_client(OwnedStream(fd),{token,ApiOperation::status,0,5},110,100),"provisioned TCP begin");
        auto pump=[](auto& x,NetworkTick now){
            ChallengeTcpResult result{ChallengeTcpProgress::pending,{}};
            for(unsigned i=0;i<200&&result.progress==ChallengeTcpProgress::pending;++i){
                result=x.step(now);if(result.progress==ChallengeTcpProgress::pending)usleep(1000);
            }
            return result;
        };
        check(pump(listener,0).progress==ChallengeTcpProgress::sent,"provisioned TCP reply sent");
        check(pump(tcp,100).claim.has_value(),"provisioned TCP reply verified");
        listener.stop();
        ChallengeListener recreated(wifi.port(),owner,status.port(),modes,5,server_seed);
        check(recreated.open(9,0)&&!recreated.reserve(token,5,0),"recreated bound listener denies dispatched operation");
        recreated.stop();
    }
    check(!client.begin({token,ApiOperation::status,0,5},110,100),
          "another bound client cannot sign consumed operation");
    ++token.operation;
    auto wire=client.begin({token,ApiOperation::status,0,5},110,100);
    check(wire.has_value()&&server.public_key()==pin,"provisioned peers construct");
    if(wire){
        auto reply=server.handle_wire(token,*wire,true,0);
        check(reply.has_value(),"provisioned signed request accepted");
        if(reply)check(client.finish(std::span(reply->bytes).first(reply->size),true,101).has_value(),"provisioned reply verified");
        SignedReplyServer recreated(wifi.port(),owner,status.port(),modes,5,server_seed);
        ChallengeClient recreated_client(owner,seed,entropy.port());
        check(!recreated.handle_wire(token,*wire,true,0)&&recreated.public_key()==pin,
              "recreated signer rejects captured same-generation wire");
        check(!recreated_client.begin({token,ApiOperation::status,0,5},110,100),
              "recreated client cannot sign same-generation replay");
        ++token.operation;
        auto next=recreated_client.begin({token,ApiOperation::status,0,5},110,100);
        check(next.has_value(),"recreated client signs fresh operation");
        if(next){
            auto response=recreated.handle_wire(token,*next,true,0);
            check(response&&recreated_client.finish(std::span(response->bytes).first(response->size),true,101),
                  "recreated peers verify fresh operation");
            check(!server.handle_wire(token,*next,true,0),"older signer shares dispatch watermark");
        }
    }
    {
        // A signed pair replacement changes both epoch and server pin.
        // Reusing the old server seed must fail even with the same client key.
        AuthKey replacement_seed{};replacement_seed.fill(0x53);
        AuthKey replacement_pin{};std::size_t pin_size=replacement_pin.size();
        std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)> replacement_key(
            EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519,nullptr,replacement_seed.data(),replacement_seed.size()),EVP_PKEY_free);
        if(!replacement_key||EVP_PKEY_get_raw_public_key(replacement_key.get(),replacement_pin.data(),&pin_size)!=1||
           pin_size!=replacement_pin.size())::thm::qualification::test_diagnostic::abort_at();
        PeerProvisionOwner rotating(root,scope);
        NetworkStatusOwner rotation_wifi(20);
        check(rotation_wifi.submit({id,1,0,LinkPhase::addressed},0)&&rotating.install(record,sig,0,0,true),"pair rotation setup");
        SignedReplyServer old_server(rotation_wifi.port(),rotating,status.port(),modes,5,server_seed);
        ChallengeClient old_client(rotating,seed,entropy.port());
        ChallengeListener old_listener(rotation_wifi.port(),rotating,status.port(),modes,5,server_seed);
        check(old_server.public_key()==pin&&old_listener.open(9,0),"old pair active");
        auto replacement=record;replacement.credential.generation=2;replacement.credential.epoch[0]=5;
        replacement.server_pin=replacement_pin;
        check(rotating.install(replacement,sign_record(scope,replacement),1,0,true)&&
              rotating.current()==replacement&&rotating.port().current()==replacement.credential,"signed replacement pair published atomically");
        check(!old_server.tick(0)&&!old_server.public_key()&&
              !old_client.begin({token,ApiOperation::status,0,5},110,100)&&
              old_listener.step(0).progress==ChallengeTcpProgress::refused&&!old_listener.port(),"replacement retires old peers");
        SignedReplyServer wrong(rotation_wifi.port(),rotating,status.port(),modes,5,server_seed);
        ChallengeListener wrong_listener(rotation_wifi.port(),rotating,status.port(),modes,5,server_seed);
        check(!wrong.public_key()&&!wrong_listener.open(9,0),"old server seed rejected under replacement pin");
        SignedReplyServer replacement_server(rotation_wifi.port(),rotating,status.port(),modes,5,replacement_seed);
        ChallengeClient replacement_client(rotating,seed,entropy.port());
        auto request=replacement_client.begin({token,ApiOperation::status,0,5},110,100);
        check(replacement_server.public_key()==replacement_pin&&request.has_value(),"replacement peers bound");
        if(request){
            auto response=replacement_server.handle_wire(token,*request,true,0);
            check(response.has_value(),"replacement pair signed reply");
            if(response)check(replacement_client.finish(std::span(response->bytes).first(response->size),true,101).has_value(),
                              "replacement pair reply verified");
        }
    }
    ChallengeListener revoked_listener(wifi.port(),owner,status.port(),modes,5,server_seed);
    check(revoked_listener.open(9,0)&&revoked_listener.port(),"listener before provision revoke");
    check(!owner.revoke(1,1,false)&&owner.revoke(1,1,true)&&!owner.current(),"approved revoke");
    check(revoked_listener.step(1).progress==ChallengeTcpProgress::refused&&!revoked_listener.port(),"provision revoke closes listener");
    SignedReplyServer revoked_server(wifi.port(),owner,status.port(),modes,5,server_seed);
    check(!revoked_server.public_key(),"revoked provision cannot construct server");
    ++token.operation;
    check(!client.begin({token,ApiOperation::status,0,5},110,101)&&!server.handle_wire(token,{},false,1)&&!server.public_key(),"revocation retires both peers");
    changed=record;changed.credential.generation=3;changed.credential.epoch[0]=4;
    auto next=sign_record(scope,changed);
    check(owner.install(changed,next,2,2,true)&&owner.current()==changed,"fresh signed generation");
    check(!owner.revoke(3,1,true)&&!owner.current()&&!owner.install(changed,next,2,3,true),"clock rollback retires provisioning");
    PeerProvisionOwner expired(root,scope);
    check(!expired.install(record,sig,0,10,true),"exclusive installation expiry");
    {
        PeerProvisionOwner lease(root,scope);
        check(lease.install(record,sig,0,0,true),"expiry fixture installed");
        SignedReplyServer expiring(wifi.port(),lease,status.port(),modes,5,server_seed);
        ChallengeClient expiry_client(lease,seed,entropy.port());
        check(expiring.public_key()==pin&&expiry_client.begin({{L::http,id,1,1},ApiOperation::status,0,5},110,100).has_value(),"separate clock domains");
        check(!expiring.handle_wire({}, {},false,10)&&!expiring.public_key()&&!lease.current()&&!lease.port().current(),"server tick clears expired views");
        check(!expiry_client.awaiting(101),"client observes server expiry without comparing clocks");
        auto reuse=record;reuse.credential.generation=2;reuse.credential.expiry=20;
        check(!lease.install(reuse,sign_record(scope,reuse),1,10,true),"expired epoch cannot immediately return");
        reuse.credential.epoch[0]=9;
        check(lease.install(reuse,sign_record(scope,reuse),1,10,true)&&lease.revoke(2,11,true),"new epoch after expiry and revoke");
        reuse.credential.generation=4;
        check(!lease.install(reuse,sign_record(scope,reuse),3,11,true),"revoked epoch cannot immediately return");
    }
    {
        ProvisionCheckpoint initial{root,scope,0,{}};
        auto bytes=encode_checkpoint(initial);
        check(valid_checkpoint(initial)&&decode_checkpoint(bytes)==initial,"canonical checkpoint round trip");
        // Compare the unchanged digest with independent OpenSSL SHA-256.
        AuthKey independent_digest{};unsigned digest_size{};
        check(EVP_Digest(bytes.data(),112,independent_digest.data(),&digest_size,EVP_sha256(),nullptr)==1&&
              digest_size==independent_digest.size()&&checkpoint_anchor(initial).digest==independent_digest,
              "independent checkpoint digest");
        // Independently construct canonical bytes, including high-bit generation
        // values and nonzero epochs; both public paths must agree exactly.
        for(auto generation:std::array<std::uint64_t,5>{0,1,0x0102030405060708ULL,0x8000000000000000ULL,0xffffffffffffffffULL}){
            auto value=initial;value.generation=generation;
            if(generation)for(std::size_t i=0;i<value.last_epoch.size();++i)
                value.last_epoch[i]=static_cast<std::uint8_t>(i+1);
            CheckpointBytes expected{};
            constexpr std::string_view magic="THMCP001";
            std::size_t pos{};
            for(char ch:magic)expected[pos++]=static_cast<std::uint8_t>(ch);
            for(auto byte:root)expected[pos++]=byte;
            for(auto byte:scope)expected[pos++]=byte;
            for(unsigned i=0;i<8;++i)expected[pos++]=static_cast<std::uint8_t>(generation>>(56U-8U*i));
            for(auto byte:value.last_epoch)expected[pos++]=byte;
            AuthKey hash{};unsigned size{};
            check(pos==112&&EVP_Digest(expected.data(),pos,hash.data(),&size,EVP_sha256(),nullptr)==1&&
                  size==hash.size(),"independent checkpoint payload digest");
            std::copy(hash.begin(),hash.end(),expected.begin()+112);
            check(encode_checkpoint(value)==expected&&checkpoint_digest(value)==hash&&
                  checkpoint_anchor(value)==CheckpointAnchor{generation,hash}&&decode_checkpoint(expected)==value,
                  "checkpoint wire and direct anchor digest parity");
        }
        auto invalid=initial;invalid.root={};
        check(!valid_checkpoint(invalid)&&!decode_checkpoint(encode_checkpoint(invalid)),"invalid root rejected by typed and wire validators");
        invalid=initial;invalid.scope={};
        check(!valid_checkpoint(invalid)&&!decode_checkpoint(encode_checkpoint(invalid)),"empty scope rejected by both validators");
        invalid=initial;invalid.last_epoch[0]=1;
        check(!valid_checkpoint(invalid)&&!decode_checkpoint(encode_checkpoint(invalid)),"generation zero epoch rejected by both validators");
        invalid.generation=1;
        check(valid_checkpoint(invalid)&&decode_checkpoint(encode_checkpoint(invalid))==invalid,"nonzero generation and epoch retained");
        invalid.last_epoch={};
        check(valid_checkpoint(invalid)&&decode_checkpoint(encode_checkpoint(invalid))==invalid,"revocation-only generation retained");
        for(std::size_t i=0;i<bytes.size();++i){
            auto corrupt=bytes;corrupt[i]^=1;
            check(!decode_checkpoint(corrupt),"single byte checkpoint corruption");
            check(!decode_checkpoint(std::span(bytes).first(i)),"checkpoint truncation");
        }
        char dir[]="/tmp/thm-checkpoint-XXXXXX";
        if(!mkdtemp(dir))::thm::qualification::test_diagnostic::abort_at();
        int fd=open(dir,O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(fd<0)::thm::qualification::test_diagnostic::abort_at();
        std::optional<ChallengeRequestBytes> old_wire;
        SessionToken old_token{};
        {
            HostCheckpointFile file(fd);
            check(!file.load()&&file.initialize(initial)&&!file.initialize(initial),"explicit file initialization only once");
            PeerProvisionOwner first(root,scope,file.test_port());
            check(first.install(record,sig,0,0,true)&&file.load()->generation==1,"actual file install and durable readback");
            NetworkStatusOwner first_wifi(20);thm::MockModes first_modes(7);
            ApiModeStatusOwner first_status(first_modes,3);PlatformEntropy first_entropy;
            check(first_wifi.submit({id,1,0,LinkPhase::addressed},0),"restart original network");
            thm::ModeEvidence first_ev{0,7,true,true};(void)first_modes.observe(first_ev);
            check(first_status.capture(first_ev),"restart original status");
            auto issued=first.issue_local_request(ApiOperation::status,0,5,0,true);
            check(issued.has_value(),"restart original issued request");
            if(!issued)::thm::qualification::test_diagnostic::abort_at();
            old_token=issued->token;
            ChallengeClient first_client(first,seed,first_entropy.port());
            SignedReplyServer first_server(first_wifi.port(),first,first_status.port(),first_modes,5,server_seed);
            old_wire=first_client.begin(*issued,110,100);
            check(old_wire.has_value(),"restart original signed request");
            if(!old_wire)::thm::qualification::test_diagnostic::abort_at();
            auto reply=first_server.handle_wire(old_token,*old_wire,true,0);
            check(reply&&first_client.finish(std::span(reply->bytes).first(reply->size),true,101),
                  "restart original exchange verified");
            // Destroy all live owners WITHOUT revoke, preserving the committed
            // checkpoint. Reopen must never resurrect the old signed authority.
        }
        {
            HostCheckpointFile file(fd);
            PeerProvisionOwner restarted(root,scope,file.test_port());
            check(!restarted.current()&&!restarted.issue_local_request(ApiOperation::status,0,5,0,true)&&
                  !restarted.install(record,sig,0,0,true),"actual file restart without revoke denies old authority");
            auto fresh=record;fresh.credential.generation=2;fresh.credential.epoch[0]=9;
            check(restarted.install(fresh,sign_record(scope,fresh),1,0,true),"actual file new signed generation");
            NetworkStatusOwner new_wifi(20);thm::MockModes new_modes(7);
            ApiModeStatusOwner new_status(new_modes,3);PlatformEntropy new_entropy;
            check(new_wifi.submit({id,1,0,LinkPhase::addressed},0),"restart fresh network");
            thm::ModeEvidence new_ev{0,7,true,true};(void)new_modes.observe(new_ev);
            check(new_status.capture(new_ev),"restart fresh status");
            auto issued=restarted.issue_local_request(ApiOperation::status,0,5,0,true);
            check(issued&&issued->token==old_token,"new generation may reuse numeric token only");
            if(!issued)::thm::qualification::test_diagnostic::abort_at();
            ChallengeClient new_client(restarted,seed,new_entropy.port());
            SignedReplyServer new_server(new_wifi.port(),restarted,new_status.port(),new_modes,5,server_seed);
            check(!new_server.handle_wire(old_token,*old_wire,true,0)&&new_server.public_key()==pin,
                  "previous generation signed frame refused before watermark");
            auto wire=new_client.begin(*issued,110,100);
            check(wire.has_value(),"fresh signed request created");
            if(!wire)::thm::qualification::test_diagnostic::abort_at();
            auto reply=new_server.handle_wire(issued->token,*wire,true,0);
            check(reply&&new_client.finish(std::span(reply->bytes).first(reply->size),true,101),
                  "stale signed frame cannot burn fresh operation");
            check(!new_server.handle_wire(issued->token,*wire,true,0),"fresh operation replay still refused");
            check(restarted.revoke(2,1,true)&&file.load()->generation==3,"actual file revoke");
        }
        {
            HostCheckpointFile file(fd);
            PeerProvisionOwner restarted(root,scope,file.test_port());
            check(!restarted.current()&&!restarted.install(record,sig,0,0,true),"actual file reopen denies old generation");
            auto fresh=record;fresh.credential.generation=4;fresh.credential.epoch[0]=10;
            check(restarted.install(fresh,sign_record(scope,fresh),3,0,true),"actual file fresh generation");
            NetworkStatusOwner file_wifi(20);
            check(file_wifi.submit({id,1,0,LinkPhase::addressed},0),"isolated file fixture network");
            ChallengeClient stored_client(restarted,seed,entropy.port());
            SignedReplyServer stored_server(file_wifi.port(),restarted,status.port(),modes,5,server_seed);
            ChallengeListener stored_listener(file_wifi.port(),restarted,status.port(),modes,5,server_seed);
            check(stored_server.public_key()==pin&&stored_listener.open(9,0),"file backed peers active");
            check(unlinkat(fd,"checkpoint.bin",0)==0,"delete live checkpoint");
            check(!stored_client.begin({{L::http,id,1,1},ApiOperation::status,0,5},110,100)&&!restarted.current(),"client checked read detects deletion without external tick");
            check(!stored_server.handle_wire({}, {},false,0)&&!stored_server.public_key(),"deleted checkpoint retires signer");
            check(stored_listener.step(0).progress==ChallengeTcpProgress::refused&&!stored_listener.port(),"deleted checkpoint closes listener");
            check(symlinkat("/dev/null",fd,"checkpoint.bin")==0&&!file.load(),"symlink checkpoint denied");
            check(unlinkat(fd,"checkpoint.bin",0)==0,"fixture symlink cleanup");
        }
        check(close(fd)==0&&rmdir(dir)==0,"native checkpoint fixture cleanup");
    }
    {
        struct Blob {
            std::optional<CheckpointBytes> saved{},pending{};
            bool fail_stage{},fail_commit{},false_commit{},short_read{};
            unsigned reads{},stages{},commits{};
        };
        Blob disk{encode_checkpoint({root,scope,0,{}})};
        CheckpointBlobPort backend{&disk,
            [](void* p,CheckpointBytes& out,std::size_t& size) noexcept{
                auto& x=*static_cast<Blob*>(p);++x.reads;
                if(!x.saved)return false;
                out=*x.saved;size=x.short_read?out.size()-1:out.size();return true;
            },
            [](void* p,CheckpointBytes const& data) noexcept{
                auto& x=*static_cast<Blob*>(p);++x.stages;
                if(x.fail_stage)return false;
                x.pending=data;return true;
            },
            [](void* p) noexcept{
                auto& x=*static_cast<Blob*>(p);++x.commits;
                if(x.fail_commit||!x.pending)return false;
                if(!x.false_commit)x.saved=x.pending;
                x.pending.reset();return true;
            }};
        {
            BlobCheckpoint file(backend);PeerProvisionOwner first(root,scope,file.test_port());
            check(first.install(record,sig,0,0,true)&&disk.stages==1&&disk.commits==1,
                  "blob stage commit and readback before activation");
            check(first.revoke(1,1,true)&&disk.stages==2&&disk.commits==2,"blob durable revoke");
        }
        auto fresh=record;fresh.credential.generation=3;fresh.credential.epoch[0]=10;
        auto fresh_signature=sign_record(scope,fresh);
        auto stable=disk.saved;
        for(unsigned fault=0;fault<3;++fault){
            disk.saved=stable;disk.pending.reset();
            disk.fail_stage=fault==0;disk.fail_commit=fault==1;disk.false_commit=fault==2;
            BlobCheckpoint file(backend);PeerProvisionOwner restarted(root,scope,file.test_port());
            check(!restarted.current()&&!restarted.install(record,sig,0,0,true),"blob restart refuses old generation");
            check(!restarted.install(fresh,fresh_signature,2,0,true)&&!restarted.current(),"blob persistence failure denies publication");
            disk.fail_stage=disk.fail_commit=disk.false_commit=false;
            check(!restarted.install(fresh,fresh_signature,2,0,true),"blob failure permanent");
        }
        disk.saved=stable;disk.pending.reset();disk.short_read=true;
        BlobCheckpoint truncated(backend);PeerProvisionOwner invalid(root,scope,truncated.test_port());
        check(!invalid.tick(0),"short blob denied");
        disk.short_read=false;disk.saved.reset();
        BlobCheckpoint missing(backend);PeerProvisionOwner absent(root,scope,missing.test_port());
        auto stages=disk.stages;
        check(!absent.install(record,sig,0,0,true)&&disk.stages==stages,"missing blob no implicit initialization");
    }
    {
        const ProvisionCheckpoint initial{root,scope,0,{}};
        struct Data {std::optional<ProvisionCheckpoint> saved;bool fail{};unsigned writes{},reads{};bool lie{};};
        struct Anchor {std::optional<CheckpointAnchor> saved;bool fail{},lie{};unsigned writes{},reads{};};
        Data data{initial};Anchor anchor{checkpoint_anchor(initial)};
        ProvisionCheckpointPort storage{&data,[](void* p) noexcept{
                auto& x=*static_cast<Data*>(p);++x.reads;return x.saved;
            },
            [](void* p,ProvisionCheckpoint const& old,ProvisionCheckpoint const& next) noexcept{
                auto& x=*static_cast<Data*>(p);++x.writes;
                if(x.fail||x.saved!=old)return false;
                if(!x.lie)x.saved=next;
                return true;
            }};
        CheckpointAnchorPort trusted{&anchor,[](void* p) noexcept{
                auto& x=*static_cast<Anchor*>(p);++x.reads;return x.saved;
            },
            [](void* p,CheckpointAnchor const& old,CheckpointAnchor const& next) noexcept{
                auto& x=*static_cast<Anchor*>(p);++x.writes;
                if(x.fail||x.saved!=old||next.generation!=old.generation+1)return false;
                if(!x.lie)x.saved=next;
                return true;
            }};
#ifdef THERMION_TEST_NVS
        {
            const ProvisionCheckpoint next{root,scope,1,record.credential.epoch};
            // Success: read-only admission, exact writable admission,
            // real signed install through the exposed port, terminal close.
            NvsTestStore disk{encode_checkpoint(initial)};
            nvs_test_store=&disk;
            anchor.saved=checkpoint_anchor(initial);
            {
                struct PreferenceStore {
                    thm::MockConfigRecord saved{thm::mock_config_schema,1,{true,1}};
                    unsigned reads{},writes{};
                    bool missing{};
                } prefs;
                struct FaultStore {
                    thm::FaultRecord saved{thm::fault_record_schema,17,1,0};
                    unsigned reads{},writes{};
                    bool uncertain{};
                } faults;
                const CandidateLocalStorage local{
                    {&prefs,[](void* p) noexcept -> thm::ConfigRead {
                        auto& x=*static_cast<PreferenceStore*>(p);++x.reads;
                        if(x.missing)return {thm::ConfigReadStatus::absent,{}};
                        return {thm::ConfigReadStatus::record,x.saved};
                    },[](void* p,thm::MockConfigRecord const& before,thm::MockConfigRecord const& after) noexcept {
                        auto& x=*static_cast<PreferenceStore*>(p);++x.writes;
                        if(x.saved!=before)return thm::ConfigCommit::not_committed;
                        x.saved=after;return thm::ConfigCommit::committed;
                    }},
                    {&faults,[](void* p) noexcept -> thm::FaultRead {
                        auto& x=*static_cast<FaultStore*>(p);++x.reads;
                        return {thm::ConfigReadStatus::record,x.saved};
                    },[](void* p,thm::FaultRecord const& before,thm::FaultRecord const& after) noexcept {
                        auto& x=*static_cast<FaultStore*>(p);++x.writes;
                        if(x.uncertain)return thm::ConfigCommit::unknown;
                        if(x.saved!=before)return thm::ConfigCommit::not_committed;
                        x.saved=after;return thm::ConfigCommit::committed;
                    }},17};
                CandidateApplication service({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,local);
                check(service.reload_preferences().status==thm::ConfigStatus::loaded&&
                      !service.restore_fault_history().unresolved&&prefs.writes==0&&faults.writes==0,
                      "local preference and historical fault admission are read only");
                check(service.update_preferences({1,{false,0},true}).status==thm::ConfigStatus::committed&&
                      service.local_display().status==thm::LocalDisplayStatus::unavailable&&
                      service.update_preferences({2,{true,2},false}).status==thm::ConfigStatus::unauthorized&&
                      service.update_preferences({2,{true,2},true}).status==thm::ConfigStatus::committed&&
                      prefs.writes==2&&service.mode().stop_asserted(),
                      "only explicit stopped preference update controls passive display");
                check(service.open_existing("thm_trust","peer",root,scope,trusted)&&
                      service.generation()==0&&disk.ro==1&&disk.rw==1&&disk.closes==1&&
                      disk.live==2&&disk.stages==0,"application durable admission");
                const auto now=platform_monotonic_tick();
                const auto expiry=platform_deadline(now,10000000);
                if(!now||!expiry)::thm::qualification::test_diagnostic::abort_at();
                auto clocked=record;clocked.credential.expiry=*expiry;
                const auto transcript=encode_peer_provision(scope,clocked);
                const auto signature=sign_record(scope,clocked);
                ProvisionPackageBytes package{};
                std::copy(transcript.begin(),transcript.end(),package.begin());
                std::copy(signature.begin(),signature.end(),package.begin()+transcript.size());
                NetworkStatusOwner wifi(10000000);
                check(wifi.submit({id,1,*now,LinkPhase::addressed},now),"durable service network");
                check(!service.start(wifi.port(),1000000,*expiry,seed,server_seed)&&
                      !service.install_package(package,0,false)&&disk.stages==0,
                      "application cannot start or install without admitted grant and approval");
                check(service.install_package(package,0,true)&&service.generation()==1&&
                      disk.saved==encode_checkpoint(next)&&disk.stages==1&&disk.commits==1&&
                      anchor.saved==checkpoint_anchor(next),"application admits signed package durably");
                check(service.start(wifi.port(),1000000,*expiry,seed,server_seed)&&
                      service.mode().stop_asserted()&&!service.mode().ready&&service.safety().inhibited()&&service.safety().latched&&
                      service.poll_idle()&&!service.revoke(1,true)&&
                      !service.install_package(package,1,true)&&disk.stages==1&&
                      service.begin_for(ApiOperation::status,0,1000000,true),
                      "durable runtime starts and excludes trust mutation during service");
                ChallengeTcpResult result{ChallengeTcpProgress::pending,{}};
                for(unsigned i=0;i<200&&result.progress==ChallengeTcpProgress::pending;++i){
                    result=service.step();
                    if(result.progress==ChallengeTcpProgress::pending)usleep(1000);
                }
                check(result.progress==ChallengeTcpProgress::verified&&result.claim&&
                      service.mode().stop_asserted()&&!service.mode().ready,
                      "durable application verifies signed response from inhibited core");
                const auto thermal=service.thermal();
                check(thermal.gate.reason==thm::MockGateReason::stop_asserted&&thermal.gate.inhibited()&&
                      thermal.regulation.numeric.status==thm::NumericStatus::inhibited&&
                      thermal.regulation.numeric.bounded_coordinate==0&&thermal.regulation.numeric.integral==0&&
                      thermal.heater.disposition==thm::IntentDisposition::stopped&&!thermal.heater.applied()&&
                      thermal.fan.user==thm::IntentDisposition::stopped&&!thermal.fan.applied()&&
                      thermal.fan.observed_need==thm::CoolingNeed::unknown&&!thermal.fan.observed_rotation()&&
                      !thermal.fan.observed_airflow(),
                      "application core preserves STOP through actual thermal denial chain");
                check(service.update_preferences({3,{false,0},true}).status==thm::ConfigStatus::unauthorized&&
                      service.restore_fault_history().unresolved&&
                      !service.record_fault_history(true).persistence_requested&&prefs.writes==2&&faults.writes==0,
                      "running service cannot mutate local storage or restore historical faults");
                prefs.missing=true;
                check(service.local_display().status==thm::LocalDisplayStatus::unavailable&&service.running(),
                      "missing preference hides history without changing service");
                prefs.missing=false;
                const auto display=service.local_display();
                check(display.status==thm::LocalDisplayStatus::timed_history&&display.retained==2&&
                      display.latest&&display.latest->signal==thm::DiagnosticSignal::gate_denied&&
                      !display.heater_applied()&&!display.fan_rotation(),
                      "local display projects bounded denial history only");
                check(service.begin_for(ApiOperation::status,0,1000000,true)&&service.active(),
                      "durable application pending exchange before local STOP");
                check(service.local_stop()==thm::LocalStopStatus::delivered_mock&&!service.running()&&
                      !service.active()&&!service.step().claim&&service.mode().stop_asserted()&&
                      !service.thermal().heater.applied()&&!service.thermal().fan.applied(),
                      "local STOP cancels actual pending exchange before passive logging");
                const auto stopped_display=service.local_display();
                check(stopped_display.status==thm::LocalDisplayStatus::timed_history&&stopped_display.retained==3&&
                      stopped_display.latest&&stopped_display.latest->signal==thm::DiagnosticSignal::stop_observed&&
                      !stopped_display.heater_applied()&&!stopped_display.fan_rotation()&&
                      !service.begin_for(ApiOperation::status,0,1000000,true),
                      "STOP history is passive and cannot restart service");
                const auto observed=service.safety().latched;
                check(observed!=0&&faults.writes==0&&
                      !service.record_fault_history(false).persistence_requested&&faults.writes==0,
                      "STOP never persists faults and absent approval does not write");
                faults.uncertain=true;
                const auto uncertain=service.record_fault_history(true);
                check(uncertain.status==thm::FaultJournalStatus::uncertain&&uncertain.pending==observed&&
                      faults.writes==1&&service.restore_fault_history().unresolved&&faults.writes==1,
                      "uncertain fault write retains pending reasons without implicit retry");
                faults.uncertain=false;
                const auto persisted=service.record_fault_history(true);
                const auto history=service.restore_fault_history();
                check(persisted.status==thm::FaultJournalStatus::committed&&persisted.pending==0&&
                      !history.unresolved&&history.retained_reasons==observed&&faults.saved.reasons==observed&&
                      service.record_fault_history(true).status==thm::FaultJournalStatus::unchanged&&
                      faults.writes==2&&service.mode().stop_asserted()&&!service.mode().ready,
                      "explicit retry confirms append-only history without rearm or duplicate write");
                service.close();
                check(disk.live==0&&disk.closes==2&&!service.running()&&!service.active()&&
                      !service.thermal().heater.applied()&&!service.thermal().fan.applied()&&
                      service.thermal().regulation.numeric.bounded_coordinate==0&&
                      !service.step().claim&&!service.generation()&&
                      service.local_stop()==thm::LocalStopStatus::unavailable&&
                      service.local_display().status==thm::LocalDisplayStatus::unavailable&&
                      !service.reload_preferences().confirmed&&service.restore_fault_history().unresolved&&
                      !service.record_fault_history(true).persistence_requested&&faults.writes==2&&
                      !service.open_existing("thm_trust","peer",root,scope,trusted)&&
                      disk.saved==encode_checkpoint(next)&&anchor.saved==checkpoint_anchor(next),
                      "application terminal close cancels service before journal and preserves checkpoint");
            }
            {
                NvsProvisionAuthority restarted;
                check(restarted.open_existing("thm_trust","peer",root,scope,trusted,0)&&
                      restarted.checkpoint_generation(0)==1,
                      "NVS restart reports verified durable generation");
                auto* live=restarted.authority();
                if(!live)::thm::qualification::test_diagnostic::abort_at();
                const auto writes=disk.stages;
                const auto package_for=[&](AuthKey const& scope_id,PeerProvision const& value){
                    ProvisionPackageBytes package{};
                    const auto transcript=encode_peer_provision(scope_id,value);
                    const auto signature=sign_record(scope_id,value); // independent OpenSSL signer
                    std::copy(transcript.begin(),transcript.end(),package.begin());
                    std::copy(signature.begin(),signature.end(),package.begin()+transcript.size());
                    return package;
                };
                const auto old=package_for(scope,record);
                check(!live->current()&&!live->install_package(old,1,0,true)&&disk.stages==writes,
                      "NVS restart refuses old signed package without writing");
                auto rotated=record;
                rotated.credential.generation=2;rotated.credential.epoch[0]^=0x55;
                auto package=package_for(scope,rotated);
                // Consume the actual public-only offline tool output. The
                // independent native transcript/signer must match bytewise.
                if(auto path=std::getenv("THERMION_PROVISION_PACKAGE")){
                    ProvisionPackageBytes external{};
                    std::ifstream input(path,std::ios::binary);
                    input.read(reinterpret_cast<char*>(external.data()),
                               static_cast<std::streamsize>(external.size()));
                    const bool exact=input.gcount()==static_cast<std::streamsize>(external.size())&&
                        input.peek()==std::char_traits<char>::eof()&&!input.bad();
                    check(exact&&external==package,"offline tool package matches independent native signer");
                    if(!exact)::thm::qualification::test_diagnostic::abort_at();
                    package=external;
                }else{
                    check(false,"offline package interoperability fixture missing");
                }
                auto wrong_scope=scope;wrong_scope[0]^=1;
                const auto foreign=package_for(wrong_scope,rotated);
                auto bad_domain=package;bad_domain[0]^=1;
                auto bad_lane=package;bad_lane[184]=255;
                auto bad_flag=package;bad_flag[185]=2;
                auto bad_signature=package;bad_signature.back()^=1;
                std::array<std::uint8_t,ProvisionPackageBytes{}.size()+1> oversized{};
                std::copy(package.begin(),package.end(),oversized.begin());
                check(!live->install_package(std::span(package).first(package.size()-1),1,0,true)&&
                      !live->install_package(oversized,1,0,true)&&
                      !live->install_package(bad_domain,1,0,true)&&
                      !live->install_package(foreign,1,0,true)&&
                      !live->install_package(bad_lane,1,0,true)&&
                      !live->install_package(bad_flag,1,0,true)&&
                      !live->install_package(bad_signature,1,0,true)&&
                      !live->install_package(package,1,0,false)&&
                      !live->install_package(package,0,0,true)&&
                      !live->current()&&disk.stages==writes,
                      "signed package rejects malformed, foreign, unapproved or stale inputs without writes");
                check(live->install_package(package,1,0,true)&&live->current()==rotated&&
                      restarted.checkpoint_generation(0)==2&&disk.stages==writes+1,
                      "NVS restart admits only fresh canonical signed package");
                anchor.saved.reset();
                check(!restarted.checkpoint_generation(0)&&!restarted.authority()&&
                      !live->current()&&disk.live==0,
                      "NVS generation observation denies lost anchor and closes journal");
            }
            // Explicit application-level durable revoke of an admitted
            // checkpoint, without starting a runtime or restoring an active grant.
            disk=NvsTestStore{encode_checkpoint(next)};
            anchor.saved=checkpoint_anchor(next);
            {
                DurableLocalService service;
                auto revoked=next;++revoked.generation;
                check(service.open_existing("thm_trust","peer",root,scope,trusted)&&
                      !service.revoke(1,false)&&disk.stages==0&&service.revoke(1,true)&&
                      service.generation()==2&&disk.stages==1&&
                      disk.saved==encode_checkpoint(revoked)&&anchor.saved==checkpoint_anchor(revoked),
                      "application explicit durable revocation advances checkpoint");
                service.stop();service.close();
            }
            // Deny missing namespace and mismatched anchor before opening
            // a writable handle. Neither can create or change a record.
            for(unsigned scenario=0;scenario<2;++scenario){
                disk=NvsTestStore{encode_checkpoint(initial)};
                disk.missing=scenario==0;
                anchor.saved=checkpoint_anchor(next);
                NvsProvisionAuthority authority;
                check(!authority.open_existing("thm_trust","peer",root,scope,trusted,0)&&
                      !authority.authority()&&disk.ro==1&&disk.rw==0&&disk.live==0&&disk.stages==0&&
                      disk.closes==(scenario==0?0U:1U),
                      "NVS failed read-only admission never exposes authority or opens writable");
            }
            // Both records individually match their anchor but differ
            // across handles: the exact admitted snapshot must still win.
            disk=NvsTestStore{encode_checkpoint(initial)};
            anchor.saved=checkpoint_anchor(initial);
            struct Change {NvsTestStore& disk;Anchor& anchor;ProvisionCheckpoint next;} change{disk,anchor,next};
            disk.change_context=&change;
            disk.before_writable=[](void* p) noexcept{
                auto& x=*static_cast<Change*>(p);
                x.disk.saved=encode_checkpoint(x.next);
                x.anchor.saved=checkpoint_anchor(x.next);
            };
            {
                NvsProvisionJournal journal;auto port=journal.port();
                check(!journal.open_existing("thm_trust","peer",root,scope,trusted)&&
                      disk.ro==1&&disk.rw==1&&disk.closes==2&&disk.live==0&&
                      disk.stages==0&&!port.load(port.context),
                      "NVS changed exact record between handles refuses publication");
            }
            disk=NvsTestStore{encode_checkpoint(initial)};
            disk.fail_commit=true;
            anchor.saved=checkpoint_anchor(initial);
            {
                NvsProvisionJournal journal;
                check(journal.open_existing("thm_trust","peer",root,scope,trusted),
                      "NVS commit failure fixture admitted");
                auto port=journal.port();PeerProvisionOwner live(root,scope,port);
                check(!live.install(record,sig,0,0,true)&&!live.current()&&
                      disk.stages==1&&disk.commits==1&&disk.live==0&&disk.closes==2&&
                      disk.saved==encode_checkpoint(initial)&&anchor.saved==checkpoint_anchor(next)&&
                      !port.load(port.context),
                      "NVS uncertain commit closes handle and withholds authority");
            }
            // A shared admitted Wi-Fi gate must retire the signed runtime
            // at the first serialized root observation, even if its own
            // transport was not polled. Exercise idle and pending service,
            // and loss first observed by either active transport itself.
            for(unsigned path=0;path<8;++path){
                const bool passive=path>=6;
                const bool pending=path!=0&&path!=6;
                disk=NvsTestStore{encode_checkpoint(initial)};
                anchor.saved=checkpoint_anchor(initial);
                struct Link {
                    WifiProfileRecord saved{1,10};
                    std::optional<WifiTrialEvidence> evidence{};
                    bool available{};
                } link;
                CandidateWifiSetup wifi{
                    {&link,[](void* p) noexcept -> std::optional<WifiProfileRecord>{
                        return static_cast<Link*>(p)->saved;
                    },[](void*,WifiSetupRequest const&) noexcept{return true;},
                    [](void* p) noexcept{return static_cast<Link*>(p)->evidence;},
                    [](void* p,WifiSetupRequest const&,WifiProfileRecord before,WifiProfileRecord after) noexcept{
                        auto& l=*static_cast<Link*>(p);
                        if(l.saved!=before)return false;
                        l.saved=after;return true;
                    },[](void*,WifiSetupRequest const&) noexcept{return true;}},
                    {&link,[](void* p,WifiSetupAction action,WifiSetupRequest const& r,NetworkTick now) noexcept{
                        auto& l=*static_cast<Link*>(p);
                        if(action==WifiSetupAction::commit){
                            l.available=true;l.evidence=WifiTrialEvidence{r,{1,1},now};
                        }
                        return true;
                    }},
                    {&link,[](void* p,std::optional<NetworkTick> now) noexcept -> std::optional<NetworkStatus>{
                        if(!now||!static_cast<Link*>(p)->available)return {};
                        return NetworkStatus{LinkPhase::addressed,{1,1},*now,*now};
                    }},10000000};
                CandidateApplication service({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},
                                             10000000,1,{}, {},passive?CandidateWifiSetup{}:wifi);
                if(passive)link.available=true;
                const auto expiry=platform_deadline(platform_monotonic_tick(),10000000);
                if(!expiry)::thm::qualification::test_diagnostic::abort_at();
                auto clocked=record;clocked.credential.expiry=*expiry;
                auto transcript=encode_peer_provision(scope,clocked);
                auto signature=sign_record(scope,clocked);
                ProvisionPackageBytes package{};
                std::copy(transcript.begin(),transcript.end(),package.begin());
                std::copy(signature.begin(),signature.end(),package.begin()+transcript.size());
                check((passive||(service.begin_wifi_setup(1,1,20,5000000,true)==WifiSetupResult::testing&&
                      service.confirm_wifi_setup(1,true)==WifiSetupResult::committed))&&
                      service.open_existing("thm_trust","peer",root,scope,trusted)&&
                      service.install_package(package,0,true)&&
                      service.start(wifi.network,1000000,*expiry,seed,server_seed)&&
                      (!pending||service.begin_for(ApiOperation::status,0,1000000,true)),
                      "shared Wi-Fi signed runtime fixture");
                if(passive){
                    // No committed Wi-Fi profile: issue only explicit
                    // existing loopback fixture work, never a station or LAN grant.
                    NetworkOwnerLoop loop(service,10000,20000);
                    if(!pending){
                        const auto turn=loop.dispatch();
                        check(turn.turn&&turn.turn->wifi==WifiConnectionState::unconfigured&&
                              turn.turn->service_running&&!turn.turn->service_active&&
                              turn.turn->cleanup_deadline==expiry&&turn.wake&&
                              turn.turn->next_wake(*expiry-1,10,100)==expiry&&
                              !service.wifi_network_port().context,
                              "unconfigured idle fixture service still has a bounded wake");
                    }else{
                        const pa::AdvisoryConfig cfg{{pa::PrinterProvider::prusa,11,22},true,true,false,10000000,0,0};
                        TcpPair pair;const int fd=pair.client;pair.client=-1;
                        OwnedStream stream(fd);
                        check(service.select_printer(wifi.network,cfg)&&
                              service.begin_printer({1,1},1,5000000)&&
                              service.begin_printer_http(std::move(stream),{L::http,{1,1},1,1},1000000),
                              "explicit passive fixture owns printer stream");
                        const auto turn=loop.dispatch(true);
                        check(turn.turn&&turn.turn->wifi==WifiConnectionState::unconfigured&&
                              turn.turn->signed_exchange&&turn.turn->printer_http==PrinterHttpProgress::pending&&
                              turn.turn->service_running&&turn.turn->service_active&&turn.wake&&
                              turn.turn->cleanup_deadline&&*turn.turn->cleanup_deadline<*expiry&&
                              turn.turn->next_wake(100,10,100)==110&&!closed_fd(fd)&&
                              !service.wifi_network_port().context,
                              "scheduled passive fixture drives both owned consumers without Wi-Fi admission");
                        const auto stopped=loop.dispatch_notifications(owner_stop_bit|owner_work_bit|owner_display_bit);
                        check(stopped.stop==thm::LocalStopStatus::delivered_mock&&!stopped.network.turn&&
                              !stopped.network.wake&&!stopped.display&&closed_fd(fd)&&!service.running()&&!service.active(),
                              "STOP closes unconfigured passive fixture transports before work");
                    }
                    if(!pending)service.stop();
                    const auto stopped=loop.dispatch(true);
                    check(stopped.turn&&stopped.turn->wifi==WifiConnectionState::unconfigured&&
                          !stopped.turn->requires_wake()&&!stopped.wake&&
                          !service.wifi_network_port().context,
                          "empty unconfigured root has no polling cadence");
                    service.close();
                    check(disk.live==0,"passive fixture closes durable handles");
                    continue;
                }
                if(path==0){
                    const auto idle=service.poll_network_turn();
                    check(idle.wifi==WifiConnectionState::admitted&&idle.service_running&&!idle.service_active&&
                          idle.cleanup_deadline==expiry&&
                          idle.next_wake(*expiry-1,10,100)==expiry,
                          "idle signed runtime supplies original listener expiry");
                }
                const auto gate=service.wifi_network_port();
                const pa::AdvisoryConfig printer_config{{pa::PrinterProvider::prusa,11,22},true,true,false,10000000,0,0};
                TcpPair pair;const int fd=pair.client;pair.client=-1;
                OwnedStream stream(fd);
                check(gate.context&&service.select_printer(gate,printer_config)&&
                      service.begin_printer({1,1},1,5000000)&&
                      service.begin_printer_http(std::move(stream),{L::http,{1,1},1,1},1000000)&&
                      service.wifi_connection_state()==WifiConnectionState::admitted&&
                      service.running()&&service.active()==pending&&!closed_fd(fd),
                      "healthy root observation preserves both consumers");
                if(path==4){
                    // Default missing display preferences must not block
                    // progress on the cooperative network owner turn.
                    check(!service.local_dashboard().enabled,"network turn independent of display");
                    const auto turn=service.poll_network_turn();
                    check(turn.wifi==WifiConnectionState::admitted&&turn.signed_exchange&&
                          turn.printer_http==PrinterHttpProgress::pending&&turn.service_running&&
                          !closed_fd(fd)&&turn.next_wake(100,10,100)==110&&turn.cleanup_deadline&&
                          *turn.cleanup_deadline<*expiry&&
                          turn.next_wake(*turn.cleanup_deadline-1,10,100)==turn.cleanup_deadline,
                          "one healthy turn drives both consumers and caps active cadence at earliest expiry");
                }
                if(path==5){
                    NetworkOwnerLoop stop_loop(service,1000000,2000000);
                    const auto before=stop_loop.dispatch();
                    check(before.turn&&before.turn->wifi==WifiConnectionState::admitted&&
                          before.turn->signed_exchange&&before.turn->printer_http==PrinterHttpProgress::pending&&
                          before.wake&&!closed_fd(fd),"STOP fixture has scheduled active consumers");
                    const auto display=stop_loop.dispatch_notifications(owner_display_bit);
                    check(display.display&&!display.display->enabled&&!display.network.turn&&
                          display.network.state==NetworkLoopState::waiting&&display.network.wake==before.wake&&
                          service.running()&&!closed_fd(fd),"disabled display event cannot advance active network work");
                    const auto stopped=stop_loop.dispatch_notifications(owner_work_bit|owner_stop_bit|owner_display_bit);
                    check(stopped.stop==thm::LocalStopStatus::delivered_mock&&!stopped.display&&!stopped.network.turn&&
                          !stopped.network.wake&&!service.running()&&!service.active()&&closed_fd(fd)&&service.mode().stop_asserted(),
                          "owner STOP cancels both consumers before any timer wake");
                    const auto after=stop_loop.dispatch();
                    check(after.state==NetworkLoopState::serviced&&after.turn&&
                          after.turn->wifi==WifiConnectionState::admitted&&!after.turn->signed_exchange&&
                          !after.turn->printer_http&&!after.turn->service_running&&!after.turn->service_active,
                          "STOP invalidates prior wake and next turn contains no stale claim");
                    const auto quiet=stop_loop.dispatch_notifications(0);
                    check(!quiet.display&&!quiet.stop&&quiet.network.state==NetworkLoopState::waiting,
                          "coalesced display is discarded by STOP");
                }
                link.available=false;
                // Check cleanup before a second observer could mask a bug.
                bool refused=false;
                if(path==2)refused=service.step_printer_http()==PrinterHttpProgress::refused;
                else if(path==3)refused=!service.step().claim;
                else if(path==4){
                    const auto turn=service.poll_network_turn();
                    refused=turn.wifi==WifiConnectionState::retired&&!turn.signed_exchange&&
                        !turn.printer_http&&!turn.service_running&&!turn.service_active&&
                        !turn.cleanup_deadline&&!turn.next_wake(100,10,100);
                }
                else refused=!gate.current(platform_monotonic_tick())&&
                    service.wifi_connection_state()==WifiConnectionState::retired;
                check(refused&&!service.running()&&!service.active()&&closed_fd(fd),
                      "first serialized network loss observer retires both consumers");
                check(service.wifi_connection_state()==WifiConnectionState::retired&&
                      !service.step().claim&&service.step_printer_http()==PrinterHttpProgress::refused,
                      "both transports remain refused after root retirement");
                link.available=true;
                check(!service.start(wifi.network,1000000,*expiry,seed,server_seed)&&
                      !service.poll_idle()&&!service.begin_for(ApiOperation::status,0,1000000,true)&&
                      service.wifi_setup_state()==WifiSetupResult::committed&&
                      service.mode().stop_asserted()&&disk.saved==encode_checkpoint(next)&&
                      anchor.saved==checkpoint_anchor(next)&&disk.stages==1&&disk.commits==1,
                      "sticky loss denies restart without durable mutation or thermal grant");
                service.close();
                check(disk.live==0,"retired signed runtime closes durable handles explicitly");
            }
            nvs_test_store=nullptr;
            // Restore the existing anchor fixture and its operation counts.
            anchor=Anchor{checkpoint_anchor(initial)};
        }
#endif
        {
            AnchoredCheckpoint joint(storage,trusted);PeerProvisionOwner first(root,scope,joint.port());
            check(first.install(record,sig,0,0,true)&&anchor.writes==1&&data.writes==1&&
                  anchor.saved==checkpoint_anchor(*data.saved),"anchor and blob committed before activation");
            check(first.revoke(1,1,true)&&anchor.saved==checkpoint_anchor(*data.saved)&&!first.current(),
                  "anchor and blob advance on revoke");
        }
        const auto saved=data.saved;const auto anchored=anchor.saved;
        {
            data.saved=initial;
            AnchoredCheckpoint joint(storage,trusted);PeerProvisionOwner rollback(root,scope,joint.port());
            check(!rollback.tick(0)&&!rollback.current(),"older blob denied by independent anchor");
        }
        {
            data.saved=saved;data.saved->last_epoch[0]^=1;
            AnchoredCheckpoint joint(storage,trusted);PeerProvisionOwner substituted(root,scope,joint.port());
            check(!substituted.tick(0),"same generation different epoch denied by anchor digest");
        }
        auto fresh=record;fresh.credential.generation=3;fresh.credential.epoch[0]=11;
        const auto fresh_sig=sign_record(scope,fresh);
        for(unsigned fault=0;fault<3;++fault){
            data.saved=saved;anchor.saved=anchored;
            data.fail=fault==2;anchor.fail=fault==0;anchor.lie=fault==1;
            const auto writes=data.writes;
            {
                AnchoredCheckpoint joint(storage,trusted);PeerProvisionOwner restarted(root,scope,joint.port());
                check(!restarted.current()&&!restarted.install(record,sig,0,0,true),"anchored restart no old authority");
                check(!restarted.install(fresh,fresh_sig,2,0,true)&&!restarted.current(),"anchor or blob failure prevents activation");
                check(data.writes-writes==(fault==2?1U:0U),"blob write only after confirmed anchor advance");
                check(!restarted.install(fresh,fresh_sig,2,0,true),"anchored failure permanently retires");
            }
            data.fail=anchor.fail=anchor.lie=false;
            if(fault==2){
                AnchoredCheckpoint joint(storage,trusted);PeerProvisionOwner stranded(root,scope,joint.port());
                check(!stranded.tick(0)&&!stranded.current(),"interrupted anchor-first commit denies restart");
            }
        }
        data.saved=saved;anchor.saved=anchored;
        AnchoredCheckpoint joint(storage,trusted);PeerProvisionOwner recovered(root,scope,joint.port());
        check(recovered.install(fresh,fresh_sig,2,0,true),"separate consistent synthetic fixture accepts fresh generation");
        anchor.saved.reset();
        check(!recovered.checked_port().current()&&!recovered.current(),"live loss of anchor retires authority");
        // Isolate one joint replacement from the enclosing provisioning
        // owner's additional readbacks. Both providers must still be read.
        const ProvisionCheckpoint next{root,scope,1,record.credential.epoch};
        data.saved=initial;anchor.saved=checkpoint_anchor(initial);
        {
            AnchoredCheckpoint joint(storage,trusted);auto port=joint.port();
            auto dr=data.reads,ar=anchor.reads,dw=data.writes,aw=anchor.writes;
            check(port.replace(port.context,initial,next)&&data.reads-dr==2&&anchor.reads-ar==3&&
                  data.writes-dw==1&&anchor.writes-aw==1&&data.saved==next&&anchor.saved==checkpoint_anchor(next),
                  "joint transition keeps exact live preflight and readback counts");
        }
        data.saved=initial;anchor.saved=checkpoint_anchor(initial);
        {
            auto wrong=initial;wrong.last_epoch[0]=1;
            AnchoredCheckpoint joint(storage,trusted);auto port=joint.port();
            auto dw=data.writes,aw=anchor.writes;
            check(!port.replace(port.context,wrong,next)&&!port.load(port.context)&&
                  data.writes==dw&&anchor.writes==aw,"invalid expected checkpoint retires without writes");
        }
        data.saved=initial;anchor.saved=checkpoint_anchor(initial);data.lie=true;
        {
            AnchoredCheckpoint joint(storage,trusted);auto port=joint.port();
            check(!port.replace(port.context,initial,next)&&data.saved==initial&&
                  anchor.saved==checkpoint_anchor(next)&&!port.load(port.context),
                  "false data acknowledgement cannot publish joint transition");
        }
        data.lie=false;
        {
            AnchoredCheckpoint joint(storage,trusted);auto port=joint.port();
            check(!port.load(port.context),"false data acknowledgement leaves restart stranded");
        }
        // Compose the real native atomic file provider with the independent
        // SYNTHETIC monotonic anchor above. Restore a valid old file rather
        // than merely corrupting a checksum. No physical anchor is implied.
        {
            char directory[]="/tmp/thm-anchored-file-XXXXXX";
            if(!mkdtemp(directory))::thm::qualification::test_diagnostic::abort_at();
            int fd=open(directory,O_RDONLY|O_DIRECTORY|O_CLOEXEC);
            if(fd<0)::thm::qualification::test_diagnostic::abort_at();
            anchor.saved=checkpoint_anchor(initial);
            HostCheckpointFile file(fd);
            check(file.initialize(initial),"anchored actual file initialized");
            {
                AnchoredCheckpoint joint(file.test_port(),trusted);
                PeerProvisionOwner live(root,scope,joint.port());
                check(live.install(record,sig,0,0,true)&&file.load()==next&&
                      anchor.saved==checkpoint_anchor(next),"anchored actual file commits before activation");
                NetworkStatusOwner rollback_wifi(20);thm::MockModes rollback_modes(7);
                ApiModeStatusOwner rollback_status(rollback_modes,3);PlatformEntropy rollback_entropy;
                check(rollback_wifi.submit({id,1,0,LinkPhase::addressed},0),"anchored rollback network");
                thm::ModeEvidence ev{0,7,true,true};(void)rollback_modes.observe(ev);
                check(rollback_status.capture(ev),"anchored rollback status");
                auto issued=live.issue_local_request(ApiOperation::status,0,5,0,true);
                check(issued.has_value(),"anchored rollback original issuance");
                if(!issued)::thm::qualification::test_diagnostic::abort_at();
                ChallengeClient client(live,seed,rollback_entropy.port());
                SignedReplyServer server(rollback_wifi.port(),live,rollback_status.port(),rollback_modes,5,server_seed);
                ChallengeListener listener(rollback_wifi.port(),live,rollback_status.port(),rollback_modes,5,server_seed);
                check(listener.open(9,0)&&server.public_key()==pin,"anchored rollback peers live");
                auto wire=client.begin(*issued,110,100);
                check(wire.has_value(),"anchored rollback signed operation");
                if(!wire||!listener.port())::thm::qualification::test_diagnostic::abort_at();
                auto response=server.handle_wire(issued->token,*wire,true,0);
                check(response&&client.finish(std::span(response->bytes).first(response->size),true,101),
                      "anchored rollback original response verified");
                // The test directory is private and disposable. A valid
                // generation-zero record is restored outside the anchor.
                check(unlinkat(fd,"checkpoint.bin",0)==0&&file.initialize(initial)&&
                      file.load()==initial&&anchor.saved==checkpoint_anchor(next),
                      "valid old file restored without advancing synthetic anchor");
                check(!server.handle_wire(issued->token,*wire,true,0)&&!server.public_key()&&!live.current(),
                      "anchored live rollback retires signer and authority");
                check(!client.awaiting(101)&&
                      !live.issue_local_request(ApiOperation::status,0,5,0,true)&&
                      listener.step(0).progress==ChallengeTcpProgress::refused&&!listener.port(),
                      "anchored live rollback closes all bound peers");
            }
            {
                AnchoredCheckpoint reopened(file.test_port(),trusted);
                PeerProvisionOwner restarted(root,scope,reopened.port());
                check(!restarted.current()&&!restarted.tick(0)&&
                      !restarted.install(record,sig,0,0,true)&&
                      !restarted.issue_local_request(ApiOperation::status,0,5,0,true),
                      "actual rolled-back file cannot restore old signed authority with anchor");
            }
            check(unlinkat(fd,"checkpoint.bin",0)==0&&close(fd)==0&&rmdir(directory)==0,
                  "anchored rollback fixture cleanup");
        }
    }
    // Compare against the previous member layout on the same host ABI.
    struct PreviousOwnerLayout {
        AuthKey root,scope;
        ProvisionCheckpoint checkpoint;
        ProvisionCheckpointPort journal;
        bool journaled,busy;
        std::optional<PeerProvision> active;
        std::optional<NetworkTick> last;
        bool retired;
    };
    static_assert(sizeof(PeerProvisionOwner)+2*sizeof(AuthKey)-3*sizeof(std::uint64_t)<=sizeof(PreviousOwnerLayout));
    std::printf("THERMION_PROVISION_OWNER_BYTES %zu previous_layout %zu\\n",
        sizeof(PeerProvisionOwner),sizeof(PreviousOwnerLayout));
    struct Journal {
        std::optional<ProvisionCheckpoint> saved;
        bool fail{},lie{};
        PeerProvisionOwner* owner{};
        bool hidden{};
        unsigned reads{};
    };
    Journal journal{ProvisionCheckpoint{root,scope,0,{}}};
    ProvisionCheckpointPort port{&journal,[](void* p) noexcept{
        auto& x=*static_cast<Journal*>(p);++x.reads;return x.saved;
    },[](void* p,ProvisionCheckpoint const& before,ProvisionCheckpoint const& after) noexcept{
        auto& x=*static_cast<Journal*>(p);
        if(x.owner)x.hidden=!x.owner->current()&&!x.owner->port().current()&&!x.owner->tick(0);
        if(x.fail||x.saved!=before)return false;
        if(!x.lie)x.saved=after;
        return true;
    }};
    {
        PeerProvisionOwner first(root,scope,port);journal.owner=&first;
        check(first.install(record,sig,0,0,true)&&journal.hidden&&journal.saved->generation==1,"checkpoint written before publication");
        NetworkStatusOwner counted_wifi(20);
        check(counted_wifi.submit({id,1,0,LinkPhase::addressed},0),"counted network fixture");
        SignedReplyServer counted(counted_wifi.port(),first,status.port(),modes,5,server_seed);
        auto reads=journal.reads;
        check(counted.tick(0)&&counted.public_key()==pin&&journal.reads-reads==1,
              "idle preflight exactly one journal read");
        reads=journal.reads;
        check(!counted.handle_wire({}, {},false,0)&&counted.public_key()==pin&&journal.reads-reads==1,
              "wire preflight exactly one journal read");
        reads=journal.reads;
        check(!counted.handle({}, {},0)&&counted.public_key()==pin&&journal.reads-reads==1,
              "typed preflight exactly one journal read");
        ChallengeListener counted_listener(counted_wifi.port(),first,status.port(),modes,5,server_seed);
        reads=journal.reads;
        check(counted_listener.open(9,0)&&journal.reads-reads==2,"listener open two independent one-read checks");
        counted_listener.stop();
        check(first.revoke(1,1,true)&&journal.saved->generation==2&&!first.current(),"revocation checkpoint");
        check(!counted.tick(1)&&!counted.public_key(),"idle preflight observes durable revoke");
        journal.owner=nullptr;
    }
    {
        PeerProvisionOwner restored(root,scope,port);journal.owner=&restored;
        check(!restored.current()&&!restored.install(record,sig,0,0,true),"restart does not restore old authority");
        auto reuse=record;reuse.credential.generation=3;
        check(!restored.install(reuse,sign_record(scope,reuse),2,0,true),"restart rejects last epoch reuse");
        reuse.credential.epoch[0]=9;
        auto valid=sign_record(scope,reuse);
        check(restored.install(reuse,valid,2,0,true)&&journal.saved->generation==3,"fresh signed generation after restart");
        journal.fail=true;
        check(!restored.revoke(3,1,true)&&!restored.current(),"failed journal revoke retires");
        journal.fail=false;
        check(!restored.install(reuse,valid,2,1,true),"journal failure no volatile fallback");
        journal.owner=nullptr;
    }
    {
        PeerProvisionOwner restored(root,scope,port);
        auto next_record=record;next_record.credential.generation=4;next_record.credential.epoch[0]=10;
        auto next_signature=sign_record(scope,next_record);
        journal.lie=true;
        check(!restored.install(next_record,next_signature,3,0,true)&&!restored.current(),"false commit acknowledgement denied by readback");
        journal.lie=false;
    }
    {
        PeerProvisionOwner mismatched(root,other_scope,port);
        check(!mismatched.tick(0)&&!mismatched.current(),"journal scope mismatch");
        PeerProvisionOwner wrong_root(pin,scope,port);
        check(!wrong_root.tick(0)&&!wrong_root.current(),"journal root mismatch");
        auto intact=journal.saved;
        journal.saved->root=pin;
        PeerProvisionOwner changed_root(root,scope,port);
        check(!changed_root.tick(0)&&!changed_root.current(),"substituted persisted root cannot become trust identity");
        journal.saved=intact;
        journal.saved.reset();
        PeerProvisionOwner missing(root,scope,port);
        check(!missing.tick(0)&&!missing.current(),"no implicit journal initialization");
    }
    {
        journal.saved=ProvisionCheckpoint{root,scope,0,{}};
        PeerProvisionOwner live(root,scope,port);
        check(live.install(record,sig,0,0,true),"network callback deletion fixture");
        struct Callback {Journal* journal;bool erase;SignedReplyServer* server{};bool nested_denied{};};
        Callback cb{&journal,false};
        NetworkStatusPort network{&cb,[](void* p,std::optional<NetworkTick> now) noexcept -> std::optional<NetworkStatus>{
            auto& x=*static_cast<Callback*>(p);
            if(x.server)x.nested_denied=!x.server->tick(now)&&!x.server->handle_wire({}, {},false,now);
            if(x.erase)x.journal->saved.reset();
            if(!now)return {};
            return NetworkStatus{LinkPhase::addressed,{1,1},*now,0};
        }};
        SignedReplyServer guarded(network,live,status.port(),modes,5,server_seed);
        check(guarded.public_key()==pin,"callback fixture signer");
        cb.server=&guarded;
        check(guarded.tick(0)&&cb.nested_denied,"idle preflight denies nested tick and wire dispatch");
        cb.erase=true;
        check(!guarded.tick(0)&&!guarded.public_key()&&!live.current(),
              "idle preflight detects network callback deletion by final combined read");
    }
}
#ifdef THERMION_TEST_NVS
void application_nvs_local_tests(){
    using namespace thm::qualification;
    struct Scope {
        LocalNvsTestStore store;
        Scope(){local_nvs_test_store=&store;}
        ~Scope(){local_nvs_test_store=nullptr;}
    };
    {
        Scope s;NvsLocalStorage local(17);
        check(!local.open_existing(false)&&s.store.ro==0&&local.open_existing(true)&&
              s.store.ro==1&&s.store.rw==1&&s.store.closes==1&&s.store.stages==0,
              "local NVS existing-record admission no automatic write");
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,
            {local.preferences(),local.faults(),17});
        check(app.reload_preferences().confirmed==thm::MockConfigRecord{1,1,{true,1}}&&
              !app.restore_fault_history().unresolved,"actual app reads canonical NVS records");
        check(!app.update_preferences({1,{true,2},false}).accepted&&
              app.update_preferences({1,{true,2},true}).status==thm::ConfigStatus::committed&&
              s.store.pref[15]==2&&s.store.pref[17]==2&&s.store.commits==1&&
              app.update_preferences({2,{true,2},true}).status==thm::ConfigStatus::unchanged&&s.store.stages==1,
              "authorized preference compare replace; no unchanged write");
        thm::MockFaultJournal journal(local.faults(),17);
        check(journal.reload().status==thm::FaultJournalStatus::loaded&&
              journal.record(1).status==thm::FaultJournalStatus::committed&&s.store.fault[23]==2&&
              s.store.fault[27]==1&&app.restore_fault_history().retained_reasons==1,
              "append-only historical reason persisted separately");
        const auto fp=local.faults();const thm::FaultRecord old{1,17,2,1};
        check(fp.commit(fp.context,old,{1,17,3,0})==thm::ConfigCommit::not_committed&&
              s.store.stages==2&&app.local_stop()==thm::LocalStopStatus::delivered_mock&&
              s.store.stages==2,"cannot clear fault history; STOP no NVS writes");
        app.close();local.close();
        check(!fp.read(fp.context).value&&!local.open_existing(true)&&s.store.closes==2,
              "borrowed ports deny after terminal close");
        NvsLocalStorage reopened(17);
        check(reopened.open_existing(true)&&reopened.preferences().read(reopened.preferences().context).value==
              thm::MockConfigRecord{1,2,{true,2}}&&reopened.faults().read(reopened.faults().context).value==old,
              "explicit reopen reads committed records");
    }
    for(unsigned fault=0;fault<3;++fault){
        Scope s;NvsLocalStorage local(17);
        if(fault==0)s.store.missing_pref=true;
        if(fault==1)s.store.fault[27]=0xff,s.store.fault[24]=0xff;
        if(fault==2)s.store.change_on_rw=true;
        check(!local.open_existing(true)&&s.store.stages==0&&!local.preferences().read(local.preferences().context).value&&
              s.store.rw==(fault==2?1U:0U)&&s.store.live==0,"missing/corrupt/changed admission refuses without write");
    }
    for(bool false_ack:{false,true}){
        Scope s;NvsLocalStorage local(17);
        check(local.open_existing(true),"ambiguous commit fixture");
        thm::MockFaultJournal journal(local.faults(),17);
        check(journal.reload().status==thm::FaultJournalStatus::loaded,"fault journal admitted");
        s.store.fail_commit=!false_ack;s.store.false_ack=false_ack;
        const auto result=journal.record(2);
        check(result.status==thm::FaultJournalStatus::uncertain&&result.pending==2&&
              s.store.live==0&&s.store.stages==1&&journal.restore_for_boot().unresolved&&
              journal.restore_for_boot().retained_reasons==2&&!local.open_existing(true)&&s.store.stages==1,
              "ambiguous or contradictory commit closes provider and retains pending reasons");
    }
}
void application_image_inspection_tests(){
    using namespace thm::qualification;
    // Same independently produced public fixture as the OpenSSL verifier.
    constexpr ImagePublicKey key{0xd7,0x5a,0x98,0x01,0x82,0xb1,0x0a,0xb7,0xd5,0x4b,0xfe,0xd3,0xc9,0x64,0x07,0x3a,0x0e,0xe1,0x72,0xf3,0xda,0xa6,0x23,0x25,0xaf,0x02,0x1a,0x68,0xf7,0x07,0x51,0x1a};
    constexpr ImageDigest digest{0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
    constexpr ImageSignature signature{0x96,0xf2,0xfa,0x92,0xcf,0xa9,0x1c,0xcd,0x4a,0xc1,0x48,0x2e,0x5b,0xfc,0x76,0x70,0xca,0x44,0x19,0xe9,0x6d,0x14,0x90,0x9f,0x36,0x71,0x61,0xf2,0x6f,0x9a,0xc1,0x21,0xa7,0x6e,0x0f,0xdc,0xc7,0x20,0xc3,0xdd,0xa0,0x25,0x3b,0xed,0x14,0xa7,0xaa,0xca,0x31,0xab,0x87,0xb9,0x6f,0x33,0x09,0xfb,0x2a,0x86,0x1d,0x74,0xb2,0x04,0xa7,0x04};
    constexpr SignedImageManifest manifest{7,3,{digest,3,BootSlot::b,4},{1,BootSlot::a,ImageDigest{1}}};
    constexpr ImageTrustPolicy policy{key,7,4,3,16};
    std::array<std::uint8_t,3> bytes{'a','b','c'};
    SignedImageView image{manifest,signature,bytes};
    // Reuse the independent public signed image vector for the installed
    // manifest path. Runtime witness is explicitly synthetic, not a
    // claim of hardware trust; no manifest bytes supplied to the adapter.
    struct BootFixture {
        InstalledManifest installed{};
        BootEvidence runtime{};
        unsigned reads{},witnesses{};
    } boot_fixture{{manifest,signature},{{2,BootSlot::b,digest},12,BootValidation::confirmed,BootSecurity::verified,true}};
    const InstalledManifestSource installed{&boot_fixture,[](void* p,BootSlot slot) noexcept -> std::optional<InstalledManifest>{
        auto& f=*static_cast<BootFixture*>(p);++f.reads;
        return slot==BootSlot::b?std::optional{f.installed}:std::nullopt;
    }};
    const BootRuntimeWitness runtime{&boot_fixture,[](void* p,BootPartitionObservation const&,
        CandidateImage const&) noexcept {
        auto& f=*static_cast<BootFixture*>(p);++f.witnesses;return std::optional{f.runtime};
    }};
    SignedBootAttestation boot_authority(policy,installed,runtime);
    BootPartitionObservation measured{BootSlot::b,0x190000,0x180000,ImageDigest{9},
        BootValidation::confirmed,12,true,4,{},true,true};
    // Canonical signed manifest bytes plus signature, exactly as stored.
    InstalledManifestBytes wire{};
    const auto encoded=encode_manifest(manifest);
    std::copy(encoded.begin(),encoded.end(),wire.begin());
    std::copy(signature.begin(),signature.end(),wire.begin()+encoded.size());
    {
        ManifestNvsTestStore store;store.b=wire;manifest_nvs_test_store=&store;
        {
            NvsInstalledManifest saved;
            auto source=saved.source();
            check(!saved.open_existing(false)&&store.ro==0&&saved.open_existing(true)&&
                  store.ro==1&&!store.rw,"installed manifest existing read-only admission");
            SignedBootAttestation persisted(policy,source,runtime);
            const auto receipt=bind_boot_observation(measured,persisted.port());
            check(receipt&&receipt->manifest_bytes==3&&receipt->evidence.running.digest==digest,
                  "actual NVS read path verifies existing signed fixture");
            check(!source.read(source.context,BootSlot::a),"absent slot refused");
            store.a=wire;
            check(!source.read(source.context,BootSlot::a),"wrong-slot signed record refused");
            store.short_read=true;
            check(!source.read(source.context,BootSlot::b),"short manifest record refused");
            store.short_read=false;
            (*store.b)[0]^=1;
            check(!source.read(source.context,BootSlot::b),"wrong wire domain refused");
            store.b=wire;store.b->back()^=1;
            check(!bind_boot_observation(measured,persisted.port()),"stored bad signature refused");
            saved.close();
            check(!saved.open_existing(true)&&!source.read(source.context,BootSlot::b)&&
                  store.closes==1&&!store.writes&&!store.rw,"close terminal and no writes");
        }
        manifest_nvs_test_store=nullptr;
    }
    {
        WifiNvsTestStore store;store.boot_epoch=true;
        store.saved={'T','H','E','1',0,0,0,0,0,0,0,17,0,0,0,0,0,0,0,1};
        wifi_nvs_test_store=&store;
        {
            NvsBootRuntime epoch(17,runtime);
            check(!epoch.reserve(1,false)&&!store.ro&&epoch.reserve(1,true)&&
                  epoch.generation()==2&&store.writes==1&&store.commits==1&&store.ro==2&&store.rw==1&&
                  store.live==5&&!epoch.reserve(2,true),
                  "existing boot epoch reserves exactly one durable generation");
            SignedBootAttestation persisted(policy,installed,epoch.witness());
            const auto receipt=bind_boot_observation(measured,persisted.port());
            check(receipt&&receipt->evidence.running.generation==2,"signed manifest uses reserved runtime generation");
            boot_fixture.runtime.running.generation=3;
            check(!bind_boot_observation(measured,persisted.port()),"independent witness cannot substitute epoch");
            boot_fixture.runtime.running.generation=2;
            store.saved[19]=1;
            check(!bind_boot_observation(measured,persisted.port())&&!epoch.generation()&&
                  !store.live&&!epoch.reserve(1,true)&&store.writes==1,
                  "persistent epoch contradiction retires witness without retry");
        }
        wifi_nvs_test_store=nullptr;
    }
    for(unsigned kind=0;kind<7;++kind){
        WifiNvsTestStore store;store.boot_epoch=true;
        store.saved={'T','H','E','1',0,0,0,0,0,0,0,17,0,0,0,0,0,0,0,1};
        if(kind==0)store.saved[11]=18;
        if(kind==1)store.changed_on_rw=true;
        if(kind==2)store.fail_commit=true;
        if(kind==3)store.false_ack=true;
        if(kind==5)store.close_drift=true;
        if(kind==6)store.reopen_missing=true;
        wifi_nvs_test_store=&store;
        {
            NvsBootRuntime epoch(17,runtime);
            check(!epoch.reserve(kind==4?2:1,true)&&!epoch.generation()&&!store.live&&
                  !epoch.reserve(1,true)&&store.writes==(kind==2||kind==3||kind>=5?1U:0U),
                  "foreign domain, drift, failed commit, false ack, stale predecessor or reopened state fail closed");
        }
        wifi_nvs_test_store=nullptr;
    }
    boot_fixture.witnesses=0;
    const auto bound=bind_boot_observation(measured,boot_authority.port());
    check(bound&&bound->manifest_bytes==3&&bound->evidence.running.digest==digest&&
          bound->evidence.running.digest!=measured.sdk_digest&&boot_fixture.witnesses==1,
          "trusted signed installed manifest binds exact transfer length and runtime identity");
    boot_fixture.installed.signature[0]^=1;
    check(!bind_boot_observation(measured,boot_authority.port())&&boot_fixture.witnesses==1,
          "bad installed signature never reaches runtime witness");
    boot_fixture.installed.signature=signature;
    ++boot_fixture.installed.manifest.image.bytes;
    check(!bind_boot_observation(measured,boot_authority.port())&&boot_fixture.witnesses==1,
          "changed signed transfer length refused");
    boot_fixture.installed.manifest=manifest;
    boot_fixture.runtime.running.generation=1;
    check(!bind_boot_observation(measured,boot_authority.port()),"boot generation must exceed signed predecessor");
    boot_fixture.runtime.running.generation=2;boot_fixture.runtime.running.digest[0]^=1;
    check(!bind_boot_observation(measured,boot_authority.port()),"runtime digest cannot replace signed identity");
    boot_fixture.runtime.running.digest=digest;boot_fixture.runtime.observed_at=11;
    check(!bind_boot_observation(measured,boot_authority.port()),"stale runtime witness refuses");
    boot_fixture.runtime.observed_at=12;
    boot_fixture.runtime.security=BootSecurity::unknown;boot_fixture.runtime.rollback_eligible=false;
    const auto untrusted=bind_boot_observation(measured,boot_authority.port());
    check(untrusted&&untrusted->evidence.security==BootSecurity::unknown&&
          !untrusted->evidence.rollback_eligible,"valid signature never promotes platform security");
    SignedBootAttestation missing_runtime(policy,installed,{});
    check(!bind_boot_observation(measured,missing_runtime.port()),"no runtime witness no boot authority");
    auto higher=policy;++higher.minimum_security_version;
    SignedBootAttestation old(higher,installed,runtime);
    check(!bind_boot_observation(measured,old.port()),"installed manifest security floor");
    CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{},policy);
    check(!app.inspect_update(image,false)&&app.inspect_update(image,true)&&
          !app.running()&&app.mode().stop_asserted()&&!app.mode().ready&&
          !app.thermal().heater.applied()&&!app.thermal().fan.applied(),
          "independent image vector verifies without execution authority");
    const auto preflight=app.maintenance_preflight(image,true);
    check(preflight.image_verified&&!preflight.mode_ready&&!preflight.safety_clear&&
          !preflight.physical_backend_admitted&&!preflight.ota_target_compatible&&app.mode().stop_asserted(),
          "valid signature is not maintenance admission");
    check(!app.maintenance_preflight(image,false).image_verified,"preflight requires explicit local approval");
    struct PlatformFixture {
        unsigned calls{};
        bool allow{true};
        CandidateImage expected{};
        BootIdentity rollback{};
    } platform{0,true,manifest.image,manifest.rollback};
    OtaTargetInspectionPort target{&platform,[](void* p,VerifiedTransfer const& t) noexcept {
        auto& f=*static_cast<PlatformFixture*>(p);++f.calls;
        return f.allow&&t.image==f.expected&&t.rollback==f.rollback&&t.integrity&&t.compatibility&&t.authorization;
    }};
    CandidateApplication composed({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{},policy,{},target);
    check(composed.inspect_update(image,true)&&platform.calls==0&&
          !composed.maintenance_preflight(image,false).ota_target_compatible&&platform.calls==0,
          "signature inspection and denied preflight do not sample platform");
    const auto matched=composed.maintenance_preflight(image,true);
    check(matched.image_verified&&matched.ota_target_compatible&&!matched.physical_backend_admitted&&
          !matched.mode_ready&&!matched.safety_clear&&platform.calls==1,
          "platform match is diagnostic only after verified transfer");
    platform.allow=false;
    check(!composed.maintenance_preflight(image,true).ota_target_compatible&&platform.calls==2,
          "fresh platform refusal not cached");
    bytes[0]^=1;
    check(!composed.maintenance_preflight(image,true).image_verified&&platform.calls==2,
          "invalid signed bytes never reach platform provider");
    bytes[0]^=1;
    bytes[0]^=1;
    check(!app.inspect_update(image,true),"changed candidate bytes refused");
    bytes[0]^=1;
    image.signature[0]^=1;
    check(!app.inspect_update(image,true),"changed image signature refused");
    image.signature=signature;
    ++image.manifest.product;
    check(!app.inspect_update(image,true),"foreign signed product refused");
    image.manifest=manifest;--image.manifest.security_version;
    check(!app.inspect_update(image,true),"older security version refused");
    image.manifest=manifest;
    check(app.inspect_update(image,true)&&app.local_stop()==thm::LocalStopStatus::delivered_mock,
          "fresh verification only; STOP independent of image inspection");
    app.close();
    check(!app.inspect_update(image,true),"closed root cannot inspect");
    CandidateApplication missing({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1);
    check(!missing.inspect_update(image,true),"no default trusted key or image policy");
}
void ota_layout_policy_tests(){
    using namespace thm::qualification;
    // Deliberately synthetic geometry, not an adopted Panda Breath layout.
    constexpr OtaGeometry g{0x400000,{0x10000,0x180000,false,false},
        {0x190000,0x180000,false,false},{0xe000,0x2000,false,false}};
    constexpr OtaLayoutPolicy policy{4,0x9000,g};
    static_assert(matches_ota_layout(policy,g));
    CandidateImage image{{},g.b.capacity,BootSlot::b,4};image.digest[0]=1;
    check(ota_image_fits(policy,g,BootSlot::a,image),"exact inactive slot capacity boundary");
    ++image.bytes;check(!ota_image_fits(policy,g,BootSlot::a,image),"one byte beyond slot refuses");
    --image.bytes;image.target=BootSlot::a;
    check(!ota_image_fits(policy,g,BootSlot::a,image),"running partition never candidate");
    image.target=BootSlot::b;image.layout=5;
    check(!ota_image_fits(policy,g,BootSlot::a,image),"signed layout ID mismatch");
    image.layout=4;
    for(unsigned kind=0;kind<6;++kind){
        auto drift=g;
        switch(kind){
        case 0:drift.flash_bytes-=0x1000;break;
        case 1:drift.a.address+=0x10000;break;
        case 2:drift.b.capacity-=0x1000;break;
        case 3:drift.metadata.address-=0x1000;break;
        case 4:drift.b.encrypted=true;break;
        default:drift.b.readonly=true;break;
        }
        check(!matches_ota_layout(policy,drift),"actual OTA geometry differs from trusted policy");
    }
    for(unsigned kind=0;kind<6;++kind){
        auto bad=policy;
        switch(kind){
        case 0:bad.id=0;break;
        case 1:bad.expected.b.address=bad.expected.a.address;break;
        case 2:bad.expected.metadata.capacity=0x1000;break;
        case 3:bad.expected.b.address=0xffff0000;break;
        case 4:bad.expected.a.address=0x11000;break;
        default:bad.reserved_end=0x10000;break;
        }
        check(!matches_ota_layout(bad,bad.expected),"self-consistent but invalid geometry refuses");
    }
    auto read_only=policy;read_only.expected.b.readonly=true;
    check(matches_ota_layout(read_only,read_only.expected)&&
          !ota_image_fits(read_only,read_only.expected,BootSlot::a,image),
          "read-only target may be observed but never admitted for write");
}
void ota_target_binding_tests(){
    using namespace thm::qualification;
    constexpr OtaGeometry g{0x400000,{0x10000,0x180000,false,false},
        {0x190000,0x180000,false,false},{0xe000,0x2000,false,false}};
    constexpr OtaLayoutPolicy policy{4,0x9000,g};
    BootPartitionObservation m{BootSlot::a,g.a.address,g.a.capacity,{},BootValidation::confirmed,12,true,4,{},true,true};
    m.sdk_digest[0]=1;
    BootEvidence boot{{9,BootSlot::a,{}},12,BootValidation::confirmed,BootSecurity::verified,true};
    boot.running.digest[0]=2;
    VerifiedTransfer transfer{{{},g.b.capacity,BootSlot::b,4},boot.running,10,true,true,true};
    transfer.image.digest[0]=3;
    check(matches_update_target(policy,g,m,boot,transfer,3),"exact independently attested rollback and inactive slot fit");
    check(!matches_update_target(policy,g,m,boot,transfer,2),"exclusive freshness deadline");
    m.sdk_other_slot_rollback_possible=false;
    check(matches_update_target(policy,g,m,boot,transfer,3),
          "other slot invalidation is not loss of confirmed running rollback identity");
    for(unsigned kind=0;kind<15;++kind){
        auto x=m;auto b=boot;auto t=transfer;auto geometry=g;
        switch(kind){
        case 0:++t.rollback.generation;break;
        case 1:t.rollback.digest[0]^=1;break;
        case 2:t.image.target=BootSlot::a;break;
        case 3:++t.image.bytes;break;
        case 4:x.layout=5;break;
        case 5:x.capacity-=0x1000;break;
        case 6:b.security=BootSecurity::unknown;break;
        case 7:b.rollback_eligible=false;break;
        case 8:t.observed_at=13;break;
        case 9:--b.observed_at;break;
        case 10:t.authorization=false;break;
        case 11:x.sdk_running_selected=false;break;
        case 12:x.sdk_rollback_enabled=false;break;
        case 13:t.image.digest=b.running.digest;break;
        default:geometry.b.readonly=true;break;
        }
        check(!matches_update_target(policy,geometry,x,b,t,3),"mismatched boot, transfer, layout or time refuses");
    }
}
void boot_hardware_consistency_tests(){
    using namespace thm::qualification;
    BootPartitionObservation measured{};
    BootEvidence evidence{};
    evidence.security=BootSecurity::verified;
    evidence.rollback_eligible=true;
    check(!hardware_consistent(measured,evidence,{}),"missing actual hardware flags deny positive trust");
    measured.hardware=BootHardwareState{false,true};
    check(!hardware_consistent(measured,evidence,{}),"flash encryption cannot replace secure boot");
    measured.hardware=BootHardwareState{true,false};
    check(hardware_consistent(measured,evidence,{})&&
          !hardware_consistent(measured,evidence,{true}),"explicit encryption policy; secure boot necessary");
    measured.hardware=BootHardwareState{true,true};
    check(hardware_consistent(measured,evidence,{true}),"both hardware prerequisites match explicit policy");
    for(auto security:{BootSecurity::unknown,BootSecurity::failed}){
        evidence.security=security;evidence.rollback_eligible=true;
        check(!hardware_consistent(measured,evidence,{true}),"negative runtime cannot claim rollback eligibility");
        evidence.rollback_eligible=false;
        check(hardware_consistent(measured,evidence,{true})&&evidence.security==security,
              "positive hardware flags never promote independent runtime evidence");
    }
}
void boot_observation_binding_tests(){
    using namespace thm::qualification;
    BootPartitionObservation measured{BootSlot::a,0x10000,0x100000,{},BootValidation::confirmed,12,true,4,{},true,true};
    measured.sdk_digest[0]=1;
    BootEvidence e{{9,BootSlot::a,{}},12,BootValidation::confirmed,BootSecurity::verified,true};
    e.running.digest[0]=2; // independent digest domain
    BootAttestation grant{measured,e,3};
    const BootAttestationPort authority{&grant,[](void* p,BootPartitionObservation const&) noexcept{
        return std::optional{*static_cast<BootAttestation*>(p)};
    }};
    check(!bind_boot_observation(measured,{})&&bind_boot_observation(measured,authority).has_value(),
          "SDK digest alone unavailable; exact independent manifest mapping admitted");
    measured.sdk_other_slot_rollback_possible=false;grant={measured,e,3};
    check(bind_boot_observation(measured,authority).has_value(),
          "other bootable app is not required to attest current confirmed rollback identity");
    for(unsigned kind=0;kind<13;++kind){
        grant={measured,e,3};
        switch(kind){
        case 0:grant.measured.sdk_digest[0]^=1;break;
        case 1:grant.evidence.running.slot=BootSlot::b;break;
        case 2:grant.evidence.running.generation=0;break;
        case 3:grant.evidence.observed_at=11;break;
        case 4:grant.evidence.security=BootSecurity::failed;break;
        case 5:grant.measured.sdk_other_slot_rollback_possible=true;break;
        case 6:grant.evidence.running.digest={};break;
        case 7:grant.measured.layout=5;break;
        case 8:grant.manifest_bytes=0;break;
        case 9:grant.manifest_bytes=measured.capacity+1;break;
        case 10:grant.measured.sdk_running_selected=false;break;
        case 11:grant.measured.sdk_rollback_enabled=false;break;
        default:grant.evidence.validation=BootValidation::pending;break;
        }
        check(!bind_boot_observation(measured,authority),"contradictory mapping/rollback grant refused");
    }
    for(unsigned kind=0;kind<2;++kind){
        auto bad=measured;
        if(kind==0)bad.sdk_running_selected=false;
        else bad.sdk_rollback_enabled=false;
        grant={bad,e,3};
        check(!bind_boot_observation(bad,authority),"matching receipt cannot override missing running rollback prerequisite");
    }
    measured.sdk_validation=BootValidation::pending;measured.sdk_other_slot_rollback_possible=false;
    e.rollback_eligible=false;grant={measured,e,3};
    check(!bind_boot_observation(measured,authority),"SDK pending cannot be promoted by attestation");
    grant.evidence.validation=BootValidation::pending;
    check(bind_boot_observation(measured,authority).has_value(),"exact pending boot is not confirmed");
    measured.sdk_validation=BootValidation::confirmed;grant={measured,e,3};
    grant.evidence.validation=BootValidation::pending;grant.evidence.security=BootSecurity::unknown;
    check(bind_boot_observation(measured,authority).has_value(),
          "SDK valid alone is not application health or trusted security");
}
void manifest_writer_tests(){
    using namespace thm::qualification;
    // Independent OpenSSL signatures using the public test seed only.
    auto make=[](SignedImageManifest m){
        InstalledManifest result{m,{}};
        auto data=encode_manifest(m);
        std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)> k(
            EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519,nullptr,seed.data(),seed.size()),EVP_PKEY_free);
        std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
        auto size=result.signature.size();
        if(!k||!ctx||EVP_DigestSignInit(ctx.get(),nullptr,nullptr,nullptr,k.get())!=1||
           EVP_DigestSign(ctx.get(),result.signature.data(),&size,data.data(),data.size())!=1||
           size!=result.signature.size())::thm::qualification::test_diagnostic::abort_at();
        return result;
    };
    const ImageTrustPolicy policy{key,7,4,3,16};
    const auto prior=make({7,3,{ImageDigest{1},3,BootSlot::a,4},{1,BootSlot::b,ImageDigest{2}}});
    const auto next=make({7,3,{ImageDigest{3},3,BootSlot::b,4},{2,BootSlot::a,ImageDigest{1}}});
    const UpdateRequest r{{1,1,1,10},next.manifest.image,next.manifest.rollback};
    const auto old=encode_installed_manifest(prior),desired=encode_installed_manifest(next);
    {
        using P=OtaRecoveryPhase;
        const OtaStagedReceipt receipt{r,{4},next,5};
        const auto record=selection_record(receipt,true);
        if(!record)::thm::qualification::test_diagnostic::abort_at();
        auto measured=BootPartitionObservation{BootSlot::b,0x190000,0x180000,ImageDigest{9},
            BootValidation::pending,1,true,4,BootHardwareState{true,false},true,true};
        auto boot=BootEvidence{{3,BootSlot::b,r.image.digest},1,BootValidation::pending,BootSecurity::verified,false};
        const auto phase=[&]() noexcept {return reconcile_ota_record(*record,policy,next,measured,boot,2,5).phase;};
        check(phase()==P::candidate_pending,"new boot uses new epoch, not old selection deadline");
        // Synthetic SDK and health doubles; no actual device permission.
        const auto pending_view=reconcile_ota_record(*record,policy,next,measured,boot,2,5);
        auto confirmed_view=pending_view;confirmed_view.phase=P::candidate_confirmed;
        confirmed_view.sdk_validation=BootValidation::confirmed;
        for(unsigned kind=0;kind<16;++kind){
            struct ConfirmationFixture {
                BootConfirmationSample before,after;
                unsigned kind{},samples{},marks{},checks{};
                Tick now{1};
            } x{{*record,pending_view},{*record,confirmed_view},kind};
            if(kind>=12){x.before.record=x.after.record=*selection_record(receipt,false);
                x.before.view.journal_completed=x.after.view.journal_completed=false;}
            x.before.view.completed_at=1;
            x.after.view.observed_at=2;x.after.view.completed_at=2;
            if(kind==1)x.before.view.sdk_validation=BootValidation::confirmed;
            if(kind==2)x.before.record=*selection_record(receipt,false);
            if(kind==3)x.before.view.observed_at=0;
            if(kind==6)++x.after.view.running->generation;
            if(kind==7)x.after.record[4]=1;
            if(kind==8)x.after.view.phase=P::candidate_pending;
            BootConfirmationOwner owner({&x,
                [](void* p,Tick) noexcept -> std::optional<BootConfirmationSample>{
                    auto& f=*static_cast<ConfirmationFixture*>(p);++f.samples;
                    return f.samples==1?f.before:f.after;
                },
                [](void* p,BootConfirmationSample const&,Tick not_before,Tick deadline) noexcept{
                    auto& f=*static_cast<ConfirmationFixture*>(p);++f.marks;
                    if(f.now<not_before||f.now>=deadline)return false;
                    f.now=2;
                    return f.kind!=5;
                },
                [](void* p) noexcept -> std::optional<Tick>{return static_cast<ConfirmationFixture*>(p)->now;}});
            BootConfirmationAuthority grant{&x,[](void* p,BootConfirmationSample const&,Tick) noexcept{
                auto& f=*static_cast<ConfirmationFixture*>(p);++f.checks;
                if(f.kind==4)f.now=11;
                if(f.kind==11)f.now=0;
                return f.kind!=10&&(f.kind!=9||f.checks==1);
            }};
            if(kind==12||kind==14||kind==15)grant.pending_reconciliation=[](void* p,BootConfirmationSample const& s,Tick) noexcept{
                auto& f=*static_cast<ConfirmationFixture*>(p);
                return f.kind!=14&&(f.kind!=15||s.view.phase==P::candidate_pending);
            };
            check(owner.confirm(grant,10,false)==BootConfirmationResult::refused&&!x.samples&&!x.marks,
                  "unapproved boot confirmation is inert");
            const auto result=owner.confirm(grant,10,true);
            const auto expected=(kind==0||kind==12)?BootConfirmationResult::confirmed:
                (kind<5||(kind>=10&&kind!=15))?BootConfirmationResult::refused:BootConfirmationResult::unknown;
            check(result==expected&&x.marks==((kind==0||(kind>=5&&kind<10)||kind==12||kind==15)?1U:0U)&&
                  owner.confirm(grant,10,true)==BootConfirmationResult::refused,
                  "exact pending boot, health admission, readback and one-shot confirmation");
        }
        for(unsigned kind=0;kind<14;++kind){
            struct RetirementFixture {
                BootConfirmationSample before,after;
                unsigned kind{},samples{},writes{};
                Tick now{1};
            } x{{*record,confirmed_view},{*record,confirmed_view},kind};
            x.before.view.completed_at=1;x.after.view.completed_at=1;
            if(kind==1)x.before.view.phase=P::candidate_pending;
            if(kind==2)x.before.record=*selection_record(receipt,false);
            if(kind==3)x.before.view.phase=P::predecessor_running;
            if(kind==5)++x.after.view.running->generation;
            if(kind==6)x.after.record[4]=1;
            BootConfirmationOwner owner({&x,
                [](void* p,Tick) noexcept -> std::optional<BootConfirmationSample>{
                    auto& f=*static_cast<RetirementFixture*>(p);
                    ++f.samples;
                    if(f.samples==3){
                        if(f.kind==10)return {};
                        auto last=f.after;
                        if(f.kind==11)++last.view.running->generation;
                        if(f.kind==12)last.record[4]=1;
                        if(f.kind==13)last.view.observed_at=0;
                        return last;
                    }
                    return f.samples==1?f.before:f.after;
                },nullptr,[](void* p) noexcept -> std::optional<Tick>{
                    return static_cast<RetirementFixture*>(p)->now;
                },[](void* p,BootConfirmationSample const&,Tick,Tick) noexcept{
                    auto& f=*static_cast<RetirementFixture*>(p);++f.writes;
                    if(f.kind==7)return ManifestCommit::unknown;
                    if(f.kind==8)f.now=11;
                    if(f.kind==9)return ManifestCommit::refused;
                    return ManifestCommit::committed;
                }});
            const BootRetirementAuthority grant{&x,[](void* p,BootConfirmationSample const&,Tick) noexcept{
                return static_cast<RetirementFixture*>(p)->kind!=4;
            }};
            check(owner.retire(grant,10,false)==BootRetirementResult::refused&&!x.samples&&!x.writes,
                  "unapproved journal retirement is inert");
            const auto result=owner.retire(grant,10,true);
            check(result==(kind==0?BootRetirementResult::retired:
                  (kind==7||kind==8)?BootRetirementResult::unknown:BootRetirementResult::refused)&&
                  x.writes==((kind==0||(kind>=7&&kind<=9))?1U:0U)&&
                  owner.retire(grant,10,true)==BootRetirementResult::refused,
                  "confirmed candidate journal retirement, exact fresh identity and terminal uncertainty");
        }
        for(unsigned kind=0;kind<11;++kind){
            struct HistoryFixture {
                BootConfirmationSample sample;
                BootIdentity history;
                unsigned kind{},writes{},reads{},pending_checks{};
            } x{{*record,confirmed_view},{3,BootSlot::b,r.image.digest},kind};
            x.sample.view.phase=P::predecessor_running;
            x.sample.view.running=BootIdentity{4,BootSlot::a,r.rollback.digest};
            x.sample.view.completed_at=1;
            if(kind==1)x.history.generation=4;
            if(kind==2)x.history.digest[0]^=1;
            if(kind>=5){
                x.sample.record=*selection_record(receipt,false);
                x.sample.view.journal_completed=false;
                if(kind==5||kind==8){
                    x.sample.view.phase=P::candidate_confirmed;
                    x.sample.view.running=BootIdentity{3,BootSlot::b,r.image.digest};
                }
                if(kind==9)x.history.generation=4;
            }
            BootConfirmationOwner owner({&x,[](void* p,Tick) noexcept{
                return std::optional{static_cast<HistoryFixture*>(p)->sample};
            },nullptr,[](void*) noexcept -> std::optional<Tick>{return 1;},
            [](void* p,BootConfirmationSample const&,Tick,Tick) noexcept{
                ++static_cast<HistoryFixture*>(p)->writes;return ManifestCommit::committed;
            }});
            BootRetirementAuthority grant{&x,[](void*,BootConfirmationSample const&,Tick) noexcept{return true;},
                [](void* p,BootConfirmationSample const&,Tick) noexcept -> std::optional<BootIdentity>{
                    auto& f=*static_cast<HistoryFixture*>(p);++f.reads;
                    if(f.kind==4&&f.reads==2)return {};
                    return f.history;
                },[](void* p,BootConfirmationSample const&,Tick) noexcept{
                    auto& f=*static_cast<HistoryFixture*>(p);++f.pending_checks;
                    return f.kind!=7&&(f.kind!=10||f.pending_checks==1);
                }};
            if(kind==3)grant.rejected_history=nullptr;
            if(kind==8)grant.pending_reconciliation=nullptr;
            const bool allowed=kind==0||kind==5||kind==6;
            check(owner.retire(grant,10,true)==(allowed?BootRetirementResult::retired:BootRetirementResult::refused)&&
                  x.writes==(allowed?1U:0U),"actual rejected history and explicit pending reconciliation required");
        }
        for(unsigned kind=0;kind<11;++kind){
            const bool predecessor=kind==1||kind==8;
            BootConfirmationSample sample{*record,confirmed_view};
            sample.view.completed_at=1;
            if(kind==2){sample.record=*selection_record(receipt,false);sample.view.journal_completed=false;}
            BootIdentity rejected{};
            if(predecessor){
                sample.view.phase=P::predecessor_running;
                sample.view.running=BootIdentity{4,r.rollback.slot,r.rollback.digest};
                rejected={3,r.image.target,r.image.digest};
                if(kind==8)rejected.generation=4;
            }
            auto message=encode_ota_archive(kind==3?18:17,sample.record,*sample.view.running,rejected,predecessor);
            OtaArchiveProof proof{};
            std::copy(message.begin(),message.end(),proof.begin());
            std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)> k(
                EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519,nullptr,seed.data(),seed.size()),EVP_PKEY_free);
            std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
            std::size_t size=64;
            if(!k||!ctx||EVP_DigestSignInit(ctx.get(),nullptr,nullptr,nullptr,k.get())!=1||
               EVP_DigestSign(ctx.get(),proof.data()+message.size(),&size,message.data(),message.size())!=1||size!=64)
                ::thm::qualification::test_diagnostic::abort_at();
            if(kind==4)proof.back()^=1;
            if(kind==5)++sample.view.running->generation;
            ManifestNvsTestStore store;store.archive=true;store.archive_proof=proof;
            if(kind==6)store.short_read=true;
            if(kind==7)store.archive_proof.reset();
            manifest_nvs_test_store=&store;
            NvsOtaArchiveSource source;
            SignedOtaArchive archive(17,key,source.port(),{&kind,
                [](void* p,BootConfirmationSample const&,Tick) noexcept{
                    const auto kind=*static_cast<unsigned*>(p);
                    if(kind==10)manifest_nvs_test_store->archive_proof.reset();
                    return kind!=9;
                }});
            const auto grant=archive.port();
            const bool valid=kind<3;
            check(grant.check(grant.context,sample,2)==valid&&
                  (!predecessor||grant.rejected_history(grant.context,sample,2)==
                       (kind==1?std::optional{rejected}:std::nullopt))&&
                  (kind!=2||grant.pending_reconciliation(grant.context,sample,2))&&
                  !store.rw&&!store.writes&&!store.live,
                  "signed archive receipt binds exact domain, journal, boot, history and fresh health");
            manifest_nvs_test_store=nullptr;
            if(kind<3){
                for(unsigned case_id=0;case_id<(kind==0?15U:1U);++case_id){
                    ManifestNvsTestStore cache;cache.archive=true;cache.allow_write=true;
                    OtaArchiveProof expected{},incoming=proof;
                    if(case_id==1)expected=proof;
                    cache.archive_proof=expected;
                    if(case_id==2)incoming.back()^=1;
                    if(case_id==3)cache.archive_proof.reset();
                    if(case_id==4)cache.drift=true;
                    if(case_id==5)cache.fail_commit=true;
                    if(case_id==6)cache.false_ack=true;
                    if(case_id==7)cache.journal_close_drift=true;
                    manifest_nvs_test_store=&cache;
                    auto live=sample;
                    struct Health {unsigned kind,calls{},samples{};OtaArchiveProof* input;BootConfirmationSample* sample;};
                    Health health{case_id,0,0,&incoming,&live};
                    const OtaArchiveObservation observation{&health,[](void* p,Tick) noexcept -> std::optional<BootConfirmationSample>{
                        auto& h=*static_cast<Health*>(p);++h.samples;
                        auto result=*h.sample;
                        const auto tick=platform_monotonic_tick();
                        if(!tick)return {};
                        result.view.observed_at=result.view.completed_at=tick;
                        if((h.kind==11&&h.samples==2)||(h.kind==12&&h.samples==3))
                            ++result.view.running->generation;
                        if(h.kind==13&&h.samples==2)result.view.observed_at=0;
                        if(h.kind==14&&h.samples==2)return {};
                        return result;
                    }};
                    const BootConfirmationAuthority authority{&health,[](void* p,BootConfirmationSample const&,Tick) noexcept{
                        auto& h=*static_cast<Health*>(p);++h.calls;
                        if(h.kind==10&&h.calls==1)h.input->back()^=1;
                        return h.kind!=8&&(h.kind!=9||h.calls<3);
                    }};
                    NvsOtaArchiveCache writer(17,key);
                    if(kind==0&&case_id==0){
                        auto firmware=key;firmware[0]^=1;
                        check(distinct_ota_archive_key(17,key,firmware)&&
                              !distinct_ota_archive_key(17,key,key)&&
                              !distinct_ota_archive_key(0,key,firmware)&&
                              !distinct_ota_archive_key(17,key,{})&&
                              !distinct_ota_archive_key(17,{},firmware),
                              "distinct provisioned archive and firmware keys required");
                        std::array<std::uint8_t,411> oversized{};
                        check(writer.import_wire(std::span(expected).first(409),incoming,observation,authority,1000000,true)==ManifestCommit::refused&&
                              writer.import_wire(expected,std::span(incoming).first(409),observation,authority,1000000,true)==ManifestCommit::refused&&
                              writer.import_wire(expected,oversized,observation,authority,1000000,true)==ManifestCommit::refused&&
                              writer.import_wire(expected,empty_ota_archive_slot(),observation,authority,1000000,true)==ManifestCommit::refused&&
                              !cache.ro&&!cache.rw&&!health.samples&&!health.calls,
                              "malformed delivery lengths and empty proof refuse before any observation or NVS");
                        check(decode_ota_archive_wire(incoming)==incoming&&
                              decode_ota_archive_wire(expected)==expected,"exact raw transfer bytes");
                    }
                    check(writer.import_wire(expected,incoming,observation,authority,1000000,false)==ManifestCommit::refused&&
                          !cache.ro&&!cache.rw,"unapproved cache import is inert");
                    const auto result=writer.import_wire(expected,incoming,observation,authority,1000000,true);
                    const auto want=(case_id<2||case_id==10)?ManifestCommit::committed:
                        (case_id>=5&&case_id<=7)||case_id==9||case_id==12?ManifestCommit::unknown:ManifestCommit::refused;
                    check(result==want&&!cache.live&&cache.writes==
                          ((case_id==0||(case_id>=5&&case_id<=7)||case_id==9||case_id==10||case_id==12)?1U:0U)&&
                          (case_id!=10||cache.archive_proof==proof)&&
                          writer.import_wire(expected,incoming,observation,authority,1000000,true)==ManifestCommit::refused,
                          "authenticated existing cache import compare, reopen, admission and no retry");
                    if(case_id==0){
                        // Just-imported NVS proof through the real verifier
                        // and generic retirement owner; boot/health doubles
                        // do not authorize actual SDK mutation.
                        struct CachedRetirement {
                            BootConfirmationSample sample;
                            unsigned writes{};
                        } f{sample};
                        NvsOtaArchiveSource source;
                        SignedOtaArchive archive(17,key,source.port(),{&f,
                            [](void*,BootConfirmationSample const&,Tick) noexcept{return true;}});
                        const auto backend=BootConfirmationBackend{&f,
                            [](void* p,Tick) noexcept{
                                return std::optional{static_cast<CachedRetirement*>(p)->sample};
                            },nullptr,[](void*) noexcept -> std::optional<Tick>{return 1;},
                            [](void* p,BootConfirmationSample const&,Tick,Tick) noexcept{
                                ++static_cast<CachedRetirement*>(p)->writes;return ManifestCommit::committed;
                            }};
                        BootConfirmationOwner retirement(backend);
                        check(retirement.retire(archive.port(),10,true)==BootRetirementResult::retired&&
                              f.writes==1,"imported NVS proof permits exact qualified retirement");
                        if(cache.archive_proof)cache.archive_proof->back()^=1;
                        BootConfirmationOwner denied(backend);
                        check(denied.retire(archive.port(),10,true)==BootRetirementResult::refused&&
                              f.writes==1,"modified cache cannot authorize retirement");
                    }
                    manifest_nvs_test_store=nullptr;
                }
            }
        }
        for(unsigned kind=0;kind<16;++kind){
            struct IssuerFixture {
                unsigned kind{},auth{},writes{},reads{},signs{};
                Tick now{1};
                std::optional<OtaArchiveMessage> stored{};
            } x{kind};
            OtaArchiveIssuer issuer(17,key,{&x,
                [](void* p,OtaArchiveMessage const&,Tick) noexcept{
                    auto& f=*static_cast<IssuerFixture*>(p);++f.auth;
                    if(f.auth==3){
                        if(f.kind==14)f.stored.reset();
                        if(f.kind==15)f.now=11;
                    }
                    return f.kind!=3&&(f.kind!=7||f.auth==1)&&(f.kind!=13||f.auth<3);
                },
                [](void* p,OtaArchiveMessage const& m) noexcept{
                    auto& f=*static_cast<IssuerFixture*>(p);++f.writes;
                    if(f.kind==4)return ManifestCommit::refused;
                    if(f.kind==5)return ManifestCommit::unknown;
                    f.stored=m;
                    if(f.kind==6)(*f.stored)[0]^=1;
                    return ManifestCommit::committed;
                },
                [](void* p,OtaArchiveMessage const&) noexcept -> std::optional<OtaArchiveMessage>{
                    auto& f=*static_cast<IssuerFixture*>(p);++f.reads;
                    if(f.kind==10&&f.reads==3)return {};
                    return f.stored;
                },
                [](void* p,OtaArchiveMessage const& m) noexcept -> std::optional<ImageSignature>{
                    auto& f=*static_cast<IssuerFixture*>(p);++f.signs;
                    if(f.kind==8)return {};
                    ImageSignature signature{};
                    std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)> k(
                        EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519,nullptr,seed.data(),seed.size()),EVP_PKEY_free);
                    std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
                    auto size=signature.size();
                    if(!k||!ctx||EVP_DigestSignInit(ctx.get(),nullptr,nullptr,nullptr,k.get())!=1||
                       EVP_DigestSign(ctx.get(),signature.data(),&size,m.data(),m.size())!=1||size!=signature.size())
                        return {};
                    if(f.kind==9)signature[0]^=1;
                    if(f.kind==11)f.now=11;
                    return signature;
                },
                [](void* p) noexcept -> std::optional<Tick>{return static_cast<IssuerFixture*>(p)->now;}});
            const bool predecessor=kind==1||kind==2;
            const BootIdentity current=predecessor?BootIdentity{4,r.rollback.slot,r.rollback.digest}:
                BootIdentity{3,r.image.target,r.image.digest};
            const BootIdentity rejected=predecessor?BootIdentity{kind==2?4U:3U,r.image.target,r.image.digest}:BootIdentity{};
            const auto raw=kind==12?*selection_record(receipt,false):*record;
            check(issuer.issue(raw,current,rejected,predecessor,10,false).status==OtaArchiveIssueStatus::refused&&
                  !x.writes&&!x.signs,"unapproved archive issuance is inert");
            const auto result=issuer.issue(raw,current,rejected,predecessor,10,true);
            const bool success=kind<2||kind==12;
            const auto expected=success?OtaArchiveIssueStatus::issued:
                kind<=4?OtaArchiveIssueStatus::refused:OtaArchiveIssueStatus::unknown;
            bool verified=!result.proof;
            if(result.proof){
                BootConfirmationSample sample{raw,confirmed_view};
                sample.view.completed_at=1;sample.view.running=current;
                sample.view.journal_completed=kind!=12;
                if(predecessor)sample.view.phase=P::predecessor_running;
                auto proof=*result.proof;
                SignedOtaArchive verifier(17,key,{&proof,[](void* p) noexcept{
                    return std::optional{*static_cast<OtaArchiveProof*>(p)};
                }},{&x,[](void*,BootConfirmationSample const&,Tick) noexcept{return true;}});
                const auto grant=verifier.port();
                verified=grant.check(grant.context,sample,2);
            }
            check(result.status==expected&&result.proof.has_value()==success&&verified&&
                  x.signs==((kind<2||kind>=8)?1U:0U)&&
                  issuer.issue(raw,current,rejected,predecessor,10,true).status==OtaArchiveIssueStatus::refused,
                  "archive signature requires independent history and exact durable readback");
        }
        {
            char directory[]="/tmp/thm-ota-archive-XXXXXX";
            if(!mkdtemp(directory))::thm::qualification::test_diagnostic::abort_at();
            const int fd=open(directory,O_RDONLY|O_DIRECTORY|O_CLOEXEC);
            if(fd<0)::thm::qualification::test_diagnostic::abort_at();
            const BootIdentity current{3,r.image.target,r.image.digest};
            const auto message=encode_ota_archive(17,*record,current,{},false);
            const auto other=encode_ota_archive(18,*record,current,{},false);
            auto filename=[](OtaArchiveMessage const& m){
                ImageDigest hash{};
                if(crypto_hash_sha256(hash.data(),m.data(),m.size())!=0)::thm::qualification::test_diagnostic::abort_at();
                std::string name;constexpr char hex[]="0123456789abcdef";
                for(auto b:hash){name+=hex[b>>4];name+=hex[b&15];}
                return name+".ota";
            };
            {
                HostOtaArchive archive(fd);
                check(!archive.read(message)&&archive.persist(message)==ManifestCommit::committed&&
                      archive.read(message)==message,"actual archive persistence and exact readback");
                check(archive.persist(message)==ManifestCommit::committed&&
                      archive.persist(other)==ManifestCommit::committed&&archive.read(message)==message,
                      "idempotent exact archive and independent record retention");
            }
            {
                HostOtaArchive archive(fd);
                check(archive.read(message)==message&&archive.read(other)==other,
                      "actual archive survives owner restart");
                const auto n=filename(message);
                const int corrupt=openat(fd,n.c_str(),O_WRONLY|O_TRUNC|O_CLOEXEC);
                if(corrupt<0||write(corrupt,"x",1)!=1||close(corrupt)!=0)::thm::qualification::test_diagnostic::abort_at();
                check(!archive.read(message)&&archive.persist(message)==ManifestCommit::refused&&
                      archive.read(other)==other,"partial archive entry never overwritten");
                if(unlinkat(fd,n.c_str(),0)!=0||symlinkat("/dev/null",fd,n.c_str())!=0)::thm::qualification::test_diagnostic::abort_at();
                check(!archive.read(message)&&archive.persist(message)==ManifestCommit::refused,
                      "archive symlink refused");
                if(unlinkat(fd,n.c_str(),0)!=0)::thm::qualification::test_diagnostic::abort_at();
                if(fchmod(fd,0755)!=0)::thm::qualification::test_diagnostic::abort_at();
                HostOtaArchive denied(fd);
                check(denied.persist(message)==ManifestCommit::refused&&!denied.read(other)&&
                      archive.persist(message)==ManifestCommit::refused&&!archive.read(other),
                      "non-private archive directory refused even after owner construction");
                if(fchmod(fd,0700)!=0)::thm::qualification::test_diagnostic::abort_at();
            }
            // Real durable files, external test signer, and the actual device
            // verifier joined through the same one-shot retirement owner.
            for(unsigned kind=0;kind<5;++kind){
                const auto domain=std::uint64_t{30}+kind;
                const bool predecessor=kind==1;
                const auto raw=kind==2?*selection_record(receipt,false):*record;
                const BootIdentity live=predecessor?BootIdentity{4,r.rollback.slot,r.rollback.digest}:current;
                const BootIdentity rejected=predecessor?BootIdentity{3,r.image.target,r.image.digest}:BootIdentity{};
                const auto msg=encode_ota_archive(domain,raw,live,rejected,predecessor);
                struct ExternalFixture {
                    unsigned kind{},checks{},signs{};
                    int fd;
                    std::string path;
                    OtaArchiveMessage expected;
                } external{kind,0,0,fd,filename(msg),msg};
                HostOtaArchiveIssuer issuer(fd,domain,key,{&external,
                    [](void* p,OtaArchiveMessage const& m,Tick) noexcept{
                        auto& f=*static_cast<ExternalFixture*>(p);++f.checks;
                        return f.kind!=3&&m==f.expected;
                    }},{&external,[](void* p,OtaArchiveMessage const& m) noexcept -> std::optional<ImageSignature>{
                        auto& f=*static_cast<ExternalFixture*>(p);++f.signs;
                        HostOtaArchive archive(f.fd);
                        if(archive.read(m)!=m)return {};
                        ImageSignature signature{};
                        std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)> k(
                            EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519,nullptr,seed.data(),seed.size()),EVP_PKEY_free);
                        std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
                        auto size=signature.size();
                        if(!k||!ctx||EVP_DigestSignInit(ctx.get(),nullptr,nullptr,nullptr,k.get())!=1||
                           EVP_DigestSign(ctx.get(),signature.data(),&size,m.data(),m.size())!=1||size!=signature.size())
                            return {};
                        if(f.kind==4&&unlinkat(f.fd,f.path.c_str(),0)!=0)::thm::qualification::test_diagnostic::abort_at();
                        return signature;
                    }});
                auto result=issuer.issue(raw,live,rejected,predecessor,10000000,true);
                const bool success=kind<3;
                check(result.status==(success?OtaArchiveIssueStatus::issued:
                      kind==3?OtaArchiveIssueStatus::refused:OtaArchiveIssueStatus::unknown)&&
                      result.proof.has_value()==success&&external.signs==(kind==3?0U:1U),
                      "real file-backed issuer never publishes without durable archive");
                if(success){
                    struct Retirement {
                        BootConfirmationSample sample;
                        OtaArchiveProof proof;
                        unsigned writes{};
                    } x{{raw,confirmed_view},*result.proof};
                    x.sample.view.running=live;x.sample.view.completed_at=1;
                    x.sample.view.journal_completed=kind!=2;
                    if(predecessor)x.sample.view.phase=P::predecessor_running;
                    SignedOtaArchive verifier(domain,key,{&x,[](void* p) noexcept{
                        return std::optional{static_cast<Retirement*>(p)->proof};
                    }},{&x,[](void*,BootConfirmationSample const&,Tick) noexcept{return true;}});
                    BootConfirmationOwner owner({&x,[](void* p,Tick) noexcept{
                        return std::optional{static_cast<Retirement*>(p)->sample};
                    },nullptr,[](void*) noexcept -> std::optional<Tick>{return 1;},
                    [](void* p,BootConfirmationSample const&,Tick,Tick) noexcept{
                        ++static_cast<Retirement*>(p)->writes;return ManifestCommit::committed;
                    }});
                    HostOtaArchive reopened(fd);
                    check(reopened.read(msg)==msg&&owner.retire(verifier.port(),10,true)==BootRetirementResult::retired&&
                          x.writes==1,"durable archive to signed proof to qualified retirement");
                    if(unlinkat(fd,external.path.c_str(),0)!=0)::thm::qualification::test_diagnostic::abort_at();
                }else{
                    HostOtaArchive reopened(fd);
                    check(!reopened.read(msg),"denied or lost archive never published");
                }
            }
            if(unlinkat(fd,filename(other).c_str(),0)!=0||close(fd)!=0||rmdir(directory)!=0)::thm::qualification::test_diagnostic::abort_at();
        }
        auto rejected_view=pending_view;rejected_view.phase=P::candidate_rejected;
        for(unsigned kind=0;kind<19;++kind){
            struct RollbackFixture {
                BootRollbackSample before,after;
                unsigned kind{},samples{},marks{},checks{},confirmation_calls{};
                Tick now{1};
            } x{{{*record,rejected_view},prior},{{*record,rejected_view},prior},kind};
            if(kind>=15){x.before.current.record=x.after.current.record=*selection_record(receipt,false);
                x.before.current.view.journal_completed=x.after.current.view.journal_completed=false;}
            x.before.current.view.completed_at=1;
            x.after.current.view.observed_at=2;x.after.current.view.completed_at=2;
            x.after.current.view.sdk_validation=BootValidation::rejected;
            if(kind==1)x.before.current.view.phase=P::candidate_pending;
            if(kind==2)x.before.predecessor.manifest.image.digest[0]^=1;
            if(kind==3)x.before.current.record[4]=1;
            if(kind==6)x.after.current.view.sdk_validation=BootValidation::pending;
            if(kind==7)x.after.predecessor.signature[0]^=1;
            if(kind==8)++x.after.current.view.running->generation;
            if(kind==14)x.after.current.record[4]=1;
            BootConfirmationOwner owner({&x,
                [](void* p,Tick) noexcept -> std::optional<BootConfirmationSample>{
                    ++static_cast<RollbackFixture*>(p)->confirmation_calls;return {};
                },[](void* p,BootConfirmationSample const&,Tick,Tick) noexcept{
                    ++static_cast<RollbackFixture*>(p)->confirmation_calls;return false;
                },
                [](void* p) noexcept -> std::optional<Tick>{return static_cast<RollbackFixture*>(p)->now;}},
                {&x,[](void* p,Tick) noexcept -> std::optional<BootRollbackSample>{
                    auto& f=*static_cast<RollbackFixture*>(p);++f.samples;
                    if(f.samples==1)return f.before;
                    if(f.samples==2){
                        if(f.kind==12)return {};
                        auto fresh=f.before;
                        if(f.kind==10)fresh.predecessor.signature[0]^=1;
                        if(f.kind==11)++fresh.current.view.running->generation;
                        return fresh;
                    }
                    return f.after;
                },[](void* p,BootRollbackSample const&,Tick floor,Tick deadline) noexcept{
                    auto& f=*static_cast<RollbackFixture*>(p);++f.marks;
                    if(f.now<floor||f.now>=deadline)return false;
                    f.now=2;return f.kind!=5;
                }});
            BootRollbackAuthority grant{&x,[](void* p,BootRollbackSample const&,Tick) noexcept{
                auto& f=*static_cast<RollbackFixture*>(p);++f.checks;
                if(f.kind==4)f.now=11;
                return f.kind!=13&&(f.kind!=9||f.checks==1);
            }};
            if(kind==15||kind==17||kind==18)grant.pending_reconciliation=[](void* p,BootConfirmationSample const& s,Tick) noexcept{
                auto& f=*static_cast<RollbackFixture*>(p);
                return (f.kind!=17||f.samples==1)&&(f.kind!=18||s.view.sdk_validation==BootValidation::pending);
            };
            check(owner.reject(grant,10,false)==BootRollbackResult::refused&&!x.samples&&!x.marks,
                  "unapproved rollback is inert");
            const auto result=owner.reject(grant,10,true);
            check(result==((kind==0||kind==15)?BootRollbackResult::predecessor_selected:
                          (kind<5||(kind>=10&&kind<14)||kind==16||kind==17)?BootRollbackResult::refused:BootRollbackResult::unknown)&&
                  x.marks==((kind==0||(kind>=5&&kind<10)||kind==14||kind==15||kind==18)?1U:0U)&&
                  owner.reject(grant,10,true)==BootRollbackResult::refused&&
                  owner.confirm({&x,[](void*,BootConfirmationSample const&,Tick) noexcept{return true;}},10,true)==
                      BootConfirmationResult::refused&&!x.confirmation_calls,
                  "qualified predecessor selection only, never reboot or rollback completion");
        }
        boot.validation=BootValidation::confirmed;boot.rollback_eligible=true;
        check(phase()==P::unavailable,"SDK pending cannot establish confirmed candidate");
        measured.sdk_validation=BootValidation::confirmed;
        check(phase()==P::candidate_confirmed,"exact signed confirmed running candidate");
        boot.validation=BootValidation::rejected;boot.rollback_eligible=false;
        check(phase()==P::candidate_rejected,"negative runtime result is diagnostic only");
        measured.sdk_validation=static_cast<BootValidation>(255);
        check(phase()==P::unavailable,"malformed SDK state cannot establish negative boot history");
        measured.sdk_validation=BootValidation::confirmed;
        boot={{3,BootSlot::a,r.rollback.digest},1,BootValidation::confirmed,BootSecurity::verified,true};
        measured.slot=BootSlot::a;measured.address=0x10000;
        check(phase()==P::predecessor_running,"new predecessor boot does not establish actual rollback history");
        boot.running.generation=2;
        check(phase()==P::awaiting_new_boot,"same predecessor generation is not post-reboot proof");
        boot.running.generation=1;
        check(phase()==P::unavailable,"older boot generation refused");
        boot.running.generation=3;boot.security=BootSecurity::unknown;
        check(phase()==P::unavailable,"untrusted runtime refused");
        boot.security=BootSecurity::verified;
        check(reconcile_ota_record(*record,policy,next,measured,boot,6,5).phase==P::unavailable&&
              reconcile_ota_record(*record,policy,next,measured,boot,0,5).phase==P::unavailable,
              "stale and future evidence refused in current epoch");
        auto bad=next;bad.signature[0]^=1;
        const auto forged=selection_record({r,{4},bad,5},true);
        check(forged&&reconcile_ota_record(*forged,policy,bad,measured,boot,2,5).phase==P::unavailable&&
              reconcile_ota_record(*record,policy,bad,measured,boot,2,5).phase==P::unavailable,
              "forged or substituted installed manifest refused");
        const auto pending=selection_record(receipt,false);
        const auto unresolved=reconcile_ota_record(*pending,policy,next,measured,boot,2,5);
        check(unresolved.phase==P::predecessor_running&&!unresolved.journal_completed,
              "pending record remains historical unresolved even with valid predecessor");
    }
    static_assert(platform_within_deadline(4,4,5)&&!platform_within_deadline(3,4,5)&&
        !platform_within_deadline(5,4,5)&&!platform_within_deadline({},4,5));
    for(unsigned kind=0;kind<12;++kind){
        ManifestNvsTestStore store;store.allow_write=true;store.a=old;
        auto input=next;
        if(kind==1)input.signature[0]^=1;
        if(kind==2)store.a.reset();
        if(kind==3)store.drift=true;
        if(kind==4)store.fail_commit=true;
        if(kind==5)store.false_ack=true;
        if(kind==6)store.b=desired;
        if(kind==7)store.short_read=true;
        if(kind==8)store.manifest_close_drift=true;
        if(kind==9)store.manifest_prior_drift=true;
        if(kind==10)store.manifest_reopen_missing=true;
        if(kind==11){store.b=desired;store.manifest_close_drift=true;}
        manifest_nvs_test_store=&store;
        NvsManifestWriter writer(policy);
        const auto outcome=writer.commit(r,input);
        const auto expected=(kind==0||kind==6)?ManifestCommit::committed:
            (kind==4||kind==5||(kind>=8&&kind<=10))?ManifestCommit::unknown:ManifestCommit::refused;
        check(outcome==expected&&!store.live&&
              writer.commit(r,next)==ManifestCommit::refused&&
              store.writes==((kind==0||kind==4||kind==5||(kind>=8&&kind<=10))?1U:0U)&&
              ((kind==2||kind==3||kind==9)||store.a==old)&&
              ((expected!=ManifestCommit::committed)||(store.b==desired&&store.ro==2)),
              "existing manifest writer exact inactive record, commit/readback and no retry");
        manifest_nvs_test_store=nullptr;
    }
}
void selection_journal_tests(){
    using namespace thm::qualification;
    const InstalledManifest m{{7,3,{ImageDigest{3},3,BootSlot::b,4},{2,BootSlot::a,ImageDigest{1}}},{}};
    const OtaStagedReceipt receipt{{{1,2,3,10},m.manifest.image,m.manifest.rollback},{4},m,5};
    const auto pending=selection_record(receipt,false),done=selection_record(receipt,true);
    {
        ManifestNvsTestStore store;store.journal=true;store.allow_write=true;store.journal_record=idle_selection_record();
        manifest_nvs_test_store=&store;
        NvsOtaSelectionJournal journal;
        check(journal.prepare(receipt)==ManifestCommit::refused&&!store.writes,"no staging admission cannot prepare journal");
        manifest_nvs_test_store=nullptr;
    }
    const auto decoded=decode_selection_record(*done);
    check(decoded&&decoded->completed&&selection_record(decoded->receipt,true)==done&&
          !decode_selection_record(idle_selection_record()),"exact historical journal round trip");
    auto malformed=*done;malformed[4]=7;
    check(!decode_selection_record(malformed),"unknown journal state refuses");
    malformed=*done;malformed[12]=0;
    check(!decode_selection_record(malformed),"zero intent identity refuses");
    check(pending&&done&&(*pending)[4]==1&&(*done)[4]==2&&(*pending)[12]==1&&
          (*pending)[44]==4&&(*pending)[52]==5,"canonical journal exact fields");
    for(unsigned kind=0;kind<9;++kind){
        ManifestNvsTestStore store;store.journal=true;store.allow_write=true;
        store.journal_record=idle_selection_record();
        if(kind==1)store.journal_record.reset();
        if(kind==2)store.journal_record=pending;
        if(kind==3)store.drift=true;
        if(kind==4)store.fail_commit=true;
        if(kind==5)store.false_ack=true;
        manifest_nvs_test_store=&store;
        NvsOtaSelectionJournal journal;
        const auto admitted=journal.admit_staging(receipt.request);
        const auto result=admitted?journal.prepare(receipt):ManifestCommit::refused;
        if(kind>=6||kind==0){
            check(result==ManifestCommit::committed&&journal.consistent(receipt)&&!journal.idle()&&
                  store.journal_record==pending&&store.writes==1,"exact pending journal before selector");
            auto final=receipt;
            if(kind==6)++final.ticket.sequence;
            if(kind==7)store.fail_commit=true;
            if(kind==8)store.journal_record=idle_selection_record();
            const auto completed=journal.complete(final);
            check(completed==(kind==0?ManifestCommit::committed:kind==7?ManifestCommit::unknown:ManifestCommit::refused)&&
                  journal.consistent(receipt)==(kind==0)&&
                  store.writes==((kind==0||kind==7)?2U:1U),"exact pending-to-completed or terminal refusal");
            if(kind==0){
                NvsOtaSelectionJournal restarted;
                check(!restarted.historical(false)&&restarted.historical(true)==done&&
                      store.journal_record==done&&!restarted.idle()&&
                      restarted.prepare(receipt)==ManifestCommit::refused&&store.writes==2,
                      "completed historical journal blocks replay across owner restart");
            }
        }else{
            check(result==((kind==4||kind==5)?ManifestCommit::unknown:ManifestCommit::refused)&&
                  !journal.consistent(receipt)&&store.writes==((kind==4||kind==5)?1U:0U),
                  "missing, unresolved, drift or uncertain journal refuses");
        }
        check(journal.prepare(receipt)==ManifestCommit::refused&&!store.live,"journal one shot and closes handles");
        manifest_nvs_test_store=nullptr;
    }
}
void retired_journal_stage_tests(){
    using namespace thm::qualification;
    const InstalledManifest m{{7,3,{ImageDigest{3},3,BootSlot::b,4},{2,BootSlot::a,ImageDigest{1}}},{}};
    const OtaStagedReceipt receipt{{{1,2,3,10},m.manifest.image,m.manifest.rollback},{4},m,5};
    for(unsigned kind=0;kind<9;++kind){
        const bool pending=kind==3||kind==4;
        const bool candidate=kind==0||kind==3;
        auto retired=*selection_record(receipt,!pending);
        retired[4]=pending?(candidate?5:6):(candidate?3:4);
        ManifestNvsTestStore store;store.journal=true;store.allow_write=true;store.journal_record=retired;
        manifest_nvs_test_store=&store;
        NvsOtaSelectionJournal journal;
        auto next=receipt;
        next.request.rollback={candidate?3U:4U,candidate?BootSlot::b:BootSlot::a,
            candidate?m.manifest.image.digest:m.manifest.rollback.digest};
        next.request.image.target=candidate?BootSlot::a:BootSlot::b;
        next.request.image.digest=ImageDigest{8};
        next.manifest.manifest.image=next.request.image;next.manifest.manifest.rollback=next.request.rollback;
        auto wrong=next.request;wrong.rollback.generation=2;
        const auto decoded=decode_retired_record(retired);
        check(decoded&&decoded->completed==!pending&&
              selection_record(decoded->receipt,!pending)==selection_record(receipt,!pending)&&
              !decode_selection_record(retired)&&
              !journal.admit_staging(wrong)&&journal.admit_staging(next.request),
              "retained history admits only newer matching boot identity");
        if(kind==2)store.journal_record=idle_selection_record();
        if(kind==5)++next.request.intent.sequence;
        if(kind==6){
            next.request.image.digest[0]^=1;
            next.manifest.manifest.image=next.request.image;
        }
        if(kind==7)store.journal_close_drift=true;
        if(kind==8)store.journal_record=idle_selection_record();
        if(kind==8)check(!journal.staging_consistent(next.request),"pre-flash stage snapshot drift is terminal");
        const auto expected=kind==7?ManifestCommit::unknown:
            (kind==2||kind==5||kind==6||kind==8)?ManifestCommit::refused:ManifestCommit::committed;
        check(journal.prepare(next)==expected&&
              store.writes==((expected==ManifestCommit::refused)?0U:1U),
              "exact stage request and base plus fresh persistent readback");
        manifest_nvs_test_store=nullptr;
    }
}
void boot_byte_readback_tests(){
    using namespace thm::qualification;
    struct Fixture {
        std::array<std::uint8_t,513> bytes{};
        std::size_t offset{},reads{};
        Tick now{12};
        bool fail{},regress{},late{};
        BootByteReader reader() noexcept {
            return {this,[](void* p,std::size_t off,std::span<std::uint8_t> out) noexcept {
                auto& f=*static_cast<Fixture*>(p);++f.reads;
                if(f.fail||off!=f.offset||off>f.bytes.size()||out.size()>f.bytes.size()-off)return false;
                std::copy_n(f.bytes.data()+off,out.size(),out.data());f.offset+=out.size();
                if(f.regress)f.now=11;
                if(f.late)f.now=20;
                return true;
            },[](void* p) noexcept -> std::optional<Tick>{return static_cast<Fixture*>(p)->now;}};
        }
    };
    Fixture f;for(std::size_t i=0;i<f.bytes.size();++i)f.bytes[i]=static_cast<std::uint8_t>(i);
    BootAttestation grant{{BootSlot::a,0x10000,0x100000,ImageDigest{1},
        BootValidation::confirmed,12,true,4},{{9,BootSlot::a,{}},12,
        BootValidation::confirmed,BootSecurity::verified,true},f.bytes.size()};
    check(crypto_hash_sha256(grant.evidence.running.digest.data(),f.bytes.data(),f.bytes.size())==0&&
          verify_boot_bytes(grant,f.reader(),20)&&f.reads==3&&f.offset==513,
          "exact full transfer readback across bounded chunks");
    for(unsigned kind=0;kind<7;++kind){
        Fixture x;x.bytes=f.bytes;auto g=grant;
        switch(kind){
        case 0:x.bytes[256]^=1;break;
        case 1:--g.manifest_bytes;break;
        case 2:x.fail=true;break;
        case 3:x.regress=true;break;
        case 4:x.late=true;break;
        case 5:g.manifest_bytes=0;break;
        default:g.manifest_bytes=g.measured.capacity+1;break;
        }
        check(!verify_boot_bytes(g,x.reader(),20),"wrong bytes/length, unavailable reader or invalid clock refuses");
    }
}
void station_credential_slot_tests(){
    using namespace thm::qualification;
    constexpr std::array<std::uint8_t,2> ssid{'T','H'};
    constexpr std::array<std::uint8_t,8> password{'x','x','x','x','x','x','x','x'};
    auto empty=[](StationCredentials const& value){
        return !value.ssid_size&&!value.password_size&&
            std::all_of(value.ssid.begin(),value.ssid.end(),[](auto b){return b==0;})&&
            std::all_of(value.password.begin(),value.password.end(),[](auto b){return b==0;});
    };
    {
        StationCredentialSlot slot;const auto port=slot.port();StationCredentials out{};
        check(!port.resolve(port.context,20,out)&&empty(out)&&
              !slot.provision(20,ssid,password,1000000,false)&&
              slot.provision(20,ssid,password,1000000,true)&&
              !slot.provision(21,ssid,password,1000000,true),
              "one locally approved volatile credential; no implicit default or replacement");
        out.password.fill('z');
        check(!port.resolve(port.context,21,out)&&empty(out),
              "foreign profile cannot read or retain output bytes");
        check(port.resolve(port.context,20,out)&&out.ssid_size==ssid.size()&&
              out.password_size==password.size()&&std::equal(ssid.begin(),ssid.end(),out.ssid.begin())&&
              std::equal(password.begin(),password.end(),out.password.begin()),
              "exact one-time credential transfer");
        check(!port.resolve(port.context,20,out)&&empty(out)&&
              !slot.provision(20,ssid,password,1000000,true),
              "consumed credential cannot be replayed or renewed");
    }
    for(unsigned kind=0;kind<4;++kind){
        StationCredentialSlot slot;const auto port=slot.port();StationCredentials out{};
        auto invalid=password;invalid[2]=0;
        const bool accepted=kind==0?slot.provision(0,ssid,password,1000000,true):
            kind==1?slot.provision(20,ssid,password,60000001,true):
            kind==2?slot.provision(20,ssid,invalid,1000000,true):
                    slot.provision(20,ssid,password,1000000,true);
        if(kind==3)slot.close();
        check(accepted==(kind==3)&&!port.resolve(port.context,20,out)&&empty(out)&&
              !slot.provision(20,ssid,password,1000000,true),
              "invalid identity/duration/secret or close leaves terminal unavailable source");
    }
}
void station_trial_driver_tests(){
    using namespace thm::qualification;
    struct Fixture {
        std::optional<WifiTrialEvidence> trial{};
        unsigned preparations{},resolves{},starts{},disconnects{},drains{},arms{};
        bool allowed{true},valid{true},started{true},drained{true},arm_ok{true};
        std::optional<NetworkTick> clock{10};
        unsigned arm_fault{},observe_fault{},observations{};
        NetworkTick radio_floor{},radio_deadline{};
        StationCredentialSource credentials() noexcept {
            return {this,[](void* p,std::uint64_t id,StationCredentials& c) noexcept {
                auto& f=*static_cast<Fixture*>(p);++f.resolves;
                if(id!=20)return false;
                c.ssid[0]='T';c.ssid[1]='H';c.ssid_size=2;
                c.password_size=f.valid?8U:7U;
                for(std::size_t i=0;i<c.password_size;++i)c.password[i]='x';
                return true;
            }};
        }
        StationRadioPort radio() noexcept {
            return {this,[](void* p,StationCredentials const& c,NetworkTick floor,NetworkTick deadline) noexcept {
                auto& f=*static_cast<Fixture*>(p);++f.starts;
                f.radio_floor=floor;f.radio_deadline=deadline;
                return f.started&&c.ssid_size==2&&c.ssid[0]=='T'&&c.password_size==8&&c.password[7]=='x';
            },[](void* p) noexcept {++static_cast<Fixture*>(p)->disconnects;return true;}};
        }
        StationTrialWitness witness() noexcept {
            return {this,[](void* p,WifiSetupRequest const&) noexcept {
                auto& f=*static_cast<Fixture*>(p);++f.preparations;return f.allowed;
            },[](void* p) noexcept{
                auto& f=*static_cast<Fixture*>(p);++f.observations;
                if(f.observe_fault==1)f.clock=11;
                if(f.observe_fault==2)f.clock.reset();
                if(f.observe_fault==3)f.clock=20;
                return f.trial;
            },
            [](void* p,WifiSetupRequest const&) noexcept {
                auto& f=*static_cast<Fixture*>(p);++f.drains;return f.drained;
            },[](void* p,WifiSetupRequest const&,std::span<std::uint8_t const> ssid,NetworkTick) noexcept {
                auto& f=*static_cast<Fixture*>(p);++f.arms;
                if(f.arm_fault==1)f.clock=20;
                if(f.arm_fault==2)f.clock=9;
                if(f.arm_fault==3)f.clock.reset();
                return f.arm_ok&&ssid.size()==2&&ssid[0]=='T'&&ssid[1]=='H';
            }};
        }
    };
    auto request=[]{
        const auto now=platform_monotonic_tick();if(!now)::thm::qualification::test_diagnostic::abort_at();
        return WifiSetupRequest{1,1,20,*now+5000000};
    };
    {
        Fixture f;StationCredentialSlot slot;
        constexpr std::array<std::uint8_t,2> ssid{'T','H'};
        constexpr std::array<std::uint8_t,8> password{'x','x','x','x','x','x','x','x'};
        check(slot.provision(20,ssid,password,5000000,true),"explicit local credential input");
        StationTrialDriver driver(slot.port(),f.radio(),f.witness());
        const auto port=driver.port();const auto r=request();
        check(port.stage(port.context,r)&&f.resolves==0&&f.starts==1&&f.preparations==2&&f.arms==1&&
              !port.observe(port.context),"station stage requires explicit witness and no inferred IP");
        const auto now=platform_monotonic_tick();if(!now)::thm::qualification::test_diagnostic::abort_at();
        f.trial=WifiTrialEvidence{r,{2,1},*now};
        f.trial->request.profile=21;
        check(!port.observe(port.context)&&!port.finish(port.context,r),"foreign trial refuses");
        f.trial->request=r;
        const auto observed=port.observe(port.context);
        check(observed&&observed->observed_at==*now&&observed->network==NetworkIdentity{2,1},
              "original attributed trial retained without retiming");
        check(port.finish(port.context,r)&&!port.observe(port.context)&&
              !port.stage(port.context,r)&&f.disconnects==0&&f.starts==1,
              "known finish releases bookkeeping without reconnect");
    }
    for(unsigned kind=0;kind<4;++kind){
        Fixture f;StationTrialDriver driver(f.credentials(),f.radio(),f.witness());
        const auto port=driver.port();const auto r=request();
        f.allowed=kind!=0;f.valid=kind!=1;f.started=kind!=2;f.drained=kind!=3;
        const auto accepted=port.stage(port.context,r);
        check(accepted==(kind==3)&&f.starts==(kind>=2?1U:0U)&&
              f.resolves==(kind==0?0U:1U),"denial, invalid secret, partial start and active trial");
        const auto clean=port.abort(port.context,r);
        check(clean==(kind!=3)&&f.disconnects==(kind>=2?1U:0U)&&f.drains==(kind>=2?1U:0U)&&
              !port.abort(port.context,r)&&!port.stage(port.context,r),
              "one cleanup, no positive quiescence without witness, no retry");
    }
    for(unsigned kind=0;kind<5;++kind){
        Fixture f;
        f.arm_fault=kind<4?kind:0;
        f.arm_ok=kind!=4;
        f.drained=kind!=4;
        StationTrialDriver driver(f.credentials(),f.radio(),f.witness(),&f,
            [](void* p) noexcept{return static_cast<Fixture*>(p)->clock;});
        const auto port=driver.port();const WifiSetupRequest r{1,1,20,20};
        const bool accepted=port.stage(port.context,r);
        check(accepted==(kind==0)&&f.arms==1&&f.starts==(kind==0?1U:0U)&&
              (kind!=0||(f.radio_floor==10&&f.radio_deadline==20)),
              "fresh arm clock required before radio, original deadline propagated");
        check(port.abort(port.context,r)==(kind!=4)&&f.drains==1&&
              f.disconnects==(kind==0?1U:0U)&&!port.abort(port.context,r)&&!port.stage(port.context,r),
              "partially armed collector fenced once without spurious disconnect or retry");
    }
    // Time failure before or during a witness callback is terminal.
    // A historical event remains valid after a later owner tick, but
    // restoring the clock cannot revive a faulted or expired attempt.
    for(unsigned kind=0;kind<6;++kind){
        Fixture f;
        StationTrialDriver driver(f.credentials(),f.radio(),f.witness(),&f,
            [](void* p) noexcept{return static_cast<Fixture*>(p)->clock;});
        const auto port=driver.port();const WifiSetupRequest r{1,1,20,20};
        check(port.stage(port.context,r),"station observation clock fixture");
        f.trial=WifiTrialEvidence{r,{2,1},11};
        f.clock=12;
        const auto historical=port.observe(port.context);
        check(historical&&historical->request==r&&historical->network==NetworkIdentity{2,1}&&
              historical->observed_at==11&&f.observations==1,
              "historical event remains valid at newer monotonic owner tick");
        f.clock=13;
        if(kind<3){
            if(kind==0)f.clock=11;
            if(kind==1)f.clock.reset();
            if(kind==2)f.clock=20;
            check(!port.observe(port.context)&&f.observations==1,
                  "invalid pre-witness clock prevents callback");
        }else{
            f.observe_fault=kind-2;
            check(!port.finish(port.context,r)&&f.observations==2,
                  "invalid post-witness clock prevents finish");
        }
        f.clock=14;f.observe_fault=0;
        const auto reads=f.observations;
        check(!port.observe(port.context)&&!port.finish(port.context,r)&&
              f.observations==reads&&port.abort(port.context,r)&&
              f.disconnects==1&&f.drains==1&&!port.abort(port.context,r)&&!port.stage(port.context,r),
              "clock recovery cannot revive attempt; one exact cleanup retained");
    }
    {
        Fixture f;StationTrialDriver driver(f.credentials(),f.radio(),f.witness());
        const auto port=driver.port();const auto r=request();
        check(port.stage(port.context,r),"finish contradiction fixture");
        const auto now=platform_monotonic_tick();if(!now)::thm::qualification::test_diagnostic::abort_at();
        f.trial=WifiTrialEvidence{r,{2,1},*now};
        check(port.observe(port.context).has_value(),"exact trial before finish");
        f.trial->network.address=2;
        check(!port.finish(port.context,r)&&port.abort(port.context,r)&&f.disconnects==1,
              "changed final evidence refuses finish and drains exact attempt");
    }
}
void wifi_device_key_tests(){
    using namespace thm::qualification;
    struct Fixture {
        unsigned checks{},roots{},derivations{},kind{};
        WifiDeviceKey* output{};
    };
    for(unsigned kind=0;kind<8;++kind){
        Fixture f;f.kind=kind;
        const WifiHardwareKeyPort root{&f,[](void* p) noexcept{
            auto& v=*static_cast<Fixture*>(p);++v.roots;
            return v.kind!=2&&(v.kind!=5||v.roots==1);
        },[](void* p,WifiKeyContext const& context,WifiDeviceKey& out) noexcept{
            auto& v=*static_cast<Fixture*>(p);++v.derivations;
            out.fill(v.kind==4?0:42);
            return v.kind!=3&&context==wifi_key_context(17);
        }};
        const WifiKeyReleaseAuthority authority{&f,[](void* p,std::uint64_t domain,
            WifiProfileRecord profile,NetworkTick) noexcept{
            auto& v=*static_cast<Fixture*>(p);++v.checks;
            if(v.output)v.output->fill(99);
            return domain==17&&profile==WifiProfileRecord{1,10}&&v.kind!=1&&
                (v.kind!=6||v.checks==1);
        }};
        WifiDeviceKeyOwner owner(17,root,authority);
        const auto source=owner.source();
        WifiDeviceKey output{};f.output=&output;output.fill(77);
        const auto now=platform_monotonic_tick();if(!now)::thm::qualification::test_diagnostic::abort_at();
        const bool ok=source.resolve(source.context,kind==7?18U:17U,{1,10},*now+1000000,output);
        check(ok==(kind==0)&&std::all_of(output.begin(),output.end(),[&](auto b){return b==(ok?42:0);})&&
              f.derivations==((kind==0||(kind>=3&&kind<=6))?1U:0U),
              "device key authority, protected hardware root and failure wipe");
    }
}
void printer_trust_profile_tests(){
    using namespace thm::qualification;
    using C=PrinterTrustCommit;
    struct Anchor {
        std::optional<CheckpointAnchor> value{};
        unsigned advances{};
        CheckpointAnchorPort port() noexcept {
            return {this,[](void* p) noexcept{return static_cast<Anchor*>(p)->value;},
                [](void* p,CheckpointAnchor const& before,CheckpointAnchor const& after) noexcept {
                    auto& a=*static_cast<Anchor*>(p);
                    if(a.value!=before||after.generation!=before.generation+1)return false;
                    a.value=after;++a.advances;return true;
                }};
        }
    };
    constexpr PrinterTrustProfile empty{17,0};
    PrinterTrustProfile profile{17,1,{1,10},{0xc0a80102,0xc0a80103,443,{"st0"}},
        ReadOnlyQuery::moonraker_status,{"thermion.test"},{},true};
    profile.ca_sha256[0]=1;
    auto disabled=empty;disabled.generation=2;
    const auto bytes=encode_printer_trust(profile);
    check(bytes.size()==164&&bytes[0]=='T'&&bytes[6]=='1'&&bytes[15]==17&&bytes[23]==1&&
          bytes[39]==10&&bytes[40]==192&&bytes[43]==2&&bytes[48]==1&&bytes[49]==187&&
          bytes[50]=='s'&&bytes[67]=='t'&&bytes[131]==1&&bytes[163]==1&&
          decode_printer_trust(bytes)==profile,"printer trust canonical record");
    auto malformed=bytes;malformed[163]=2;
    check(!decode_printer_trust(malformed),"printer trust rejects noncanonical enabled flag");
    malformed=bytes;malformed[100]=1;
    check(!decode_printer_trust(malformed),"printer trust rejects noncanonical name padding");
    PrinterTrustNvsTestStore store;store.saved=encode_printer_trust(empty);
    printer_trust_nvs_test_store=&store;
    WifiNvsTestStore wifi;wifi_nvs_test_store=&wifi;
    Anchor anchor{printer_trust_anchor(empty)};
    check(NvsPrinterTrustStore::load(17,anchor.port())==empty&&!NvsPrinterTrustStore::load(18,anchor.port()),
          "printer trust anchored deployment");
    check(NvsPrinterTrustStore::replace(empty,profile,anchor.port(),1000000,false)==C::refused&&!store.writes,
          "printer trust explicit provisioning approval");
    check(NvsPrinterTrustStore::replace(empty,profile,anchor.port(),1000000,true)==C::committed&&
          anchor.advances==1&&store.writes==1&&store.commits==1&&
          NvsPrinterTrustStore::load(17,anchor.port())==profile,"printer trust durable provisioning");
    const SessionToken token{TransportLane::http,{1,1},1,1};
    {
        NvsPrinterTrustAuthority wrong_wifi(17,anchor.port());
        wifi.saved[19]=11;
        check(!wrong_wifi.issue(token,5000000,true),"printer trust refuses different Wi-Fi profile");
        wifi.saved[19]=10;
    }
    {
        NvsPrinterTrustAuthority abandoned(17,anchor.port());
        const auto port=abandoned.port();
        if(!abandoned.issue(token,5000000,true))::thm::qualification::test_diagnostic::abort_at();
        const auto now=platform_monotonic_tick(),deadline=platform_deadline(now,1000000);
        if(!deadline)::thm::qualification::test_diagnostic::abort_at();
        const LanTlsAdmission request{profile.endpoint,token,profile.query,profile.name.data(),profile.ca_sha256,*deadline};
        if(!port.claim(port.context,request,*now))::thm::qualification::test_diagnostic::abort_at();
        port.finish(port.context,request,false);
        auto second=token;++second.operation;
        check(!abandoned.renew(second,5000000,true),"printer trust unsuccessful release terminal");
    }
    {
        NvsPrinterTrustAuthority repeat(17,anchor.port());
        auto port=repeat.port();
        auto second=token;++second.operation;
        auto skipped=second;++skipped.operation;
        auto foreign=second;++foreign.session;
        const auto writes=store.writes;
        check(repeat.issue(token,5000000,true)&&!repeat.renew(second,5000000,true),
              "printer trust renewal requires finished grant");
        const auto now=platform_monotonic_tick(),deadline=platform_deadline(now,1000000);
        if(!deadline)::thm::qualification::test_diagnostic::abort_at();
        const LanTlsAdmission request{profile.endpoint,token,profile.query,profile.name.data(),profile.ca_sha256,*deadline};
        check(port.claim(port.context,request,*now)&&!repeat.renew(second,5000000,true),
              "printer trust renewal refuses active grant");
        port.finish(port.context,request,true);
        check(!repeat.renew(token,5000000,true)&&!repeat.renew(skipped,5000000,true)&&
              !repeat.renew(foreign,5000000,true)&&!repeat.renew(second,5000000,false)&&
              repeat.renew(second,5000000,true)&&store.writes==writes,
              "printer trust exact next renewal without flash writes");
        const auto now2=platform_monotonic_tick(),deadline2=platform_deadline(now2,1000000);
        if(!deadline2)::thm::qualification::test_diagnostic::abort_at();
        const LanTlsAdmission next_request{profile.endpoint,second,profile.query,profile.name.data(),profile.ca_sha256,*deadline2};
        check(!port.claim(port.context,request,*now2)&&port.claim(port.context,next_request,*now2)&&
              port.check(port.context,next_request,*now2),"printer trust stable port new grant only");
        port.finish(port.context,next_request,true);
        auto replacement=token;++replacement.session;
        check(!repeat.restart(replacement,5000000,true)&&repeat.complete_run()&&
              !repeat.renew(skipped,5000000,true)&&!repeat.restart(token,5000000,true)&&
              !repeat.restart(replacement,5000000,false)&&repeat.restart(replacement,5000000,true),
              "printer trust replacement only after approved completed run");
        const auto next_now=platform_monotonic_tick(),next_deadline=platform_deadline(next_now,1000000);
        if(!next_deadline)::thm::qualification::test_diagnostic::abort_at();
        const LanTlsAdmission replacement_request{profile.endpoint,replacement,profile.query,profile.name.data(),profile.ca_sha256,*next_deadline};
        check(!port.claim(port.context,next_request,*next_now)&&port.claim(port.context,replacement_request,*next_now),
              "printer trust replacement rejects old session");
        port.finish(port.context,replacement_request,false);
        check(!repeat.complete_run(),"printer trust failed replacement cannot complete");
        repeat.revoke();
        check(!repeat.renew(skipped,5000000,true),"printer trust explicit revoke prevents renewal");
    }
    {
        NvsPrinterTrustAuthority authority(17,anchor.port());
        auto port=authority.port();
        check(!authority.issue(token,5000000,false)&&authority.issue(token,5000000,true)&&
              !authority.issue(token,5000000,true),"printer trust fresh one-operation issuance");
        const auto now=platform_monotonic_tick(),deadline=platform_deadline(now,1000000);
        if(!deadline)::thm::qualification::test_diagnostic::abort_at();
        const LanTlsAdmission request{profile.endpoint,token,profile.query,profile.name.data(),profile.ca_sha256,*deadline};
        check(port.claim(port.context,request,*now)&&port.check(port.context,request,*now)&&
              !port.claim(port.context,request,*now),"printer trust live anchored grant");
        check(NvsPrinterTrustStore::replace(profile,disabled,anchor.port(),1000000,true)==C::committed&&
              !port.check(port.context,request,*now),"printer trust durable revocation invalidates active grant");
        port.finish(port.context,request,true);
        store.saved=bytes;
        check(!NvsPrinterTrustStore::load(17,anchor.port())&&!port.claim(port.context,request,*now),
              "printer trust rejects restored stale generation");
        store.saved=encode_printer_trust(disabled);
    }
    {
        NvsPrinterTrustAuthority restarted(17,anchor.port());
        check(!restarted.issue(token,5000000,true),"printer trust disabled persists across restart");
    }
    store.saved[15]^=1;
    check(!NvsPrinterTrustStore::load(17,anchor.port()),"printer trust rejects modified record");
    store.saved=encode_printer_trust(disabled);
    store.short_read=true;
    check(!NvsPrinterTrustStore::load(17,anchor.port()),"printer trust rejects truncated record");
    store.short_read=false;
    auto next=profile;next.generation=3;
    store.fail_commit=true;
    check(NvsPrinterTrustStore::replace(disabled,next,anchor.port(),1000000,true)==C::unknown&&
          anchor.advances==3&&!NvsPrinterTrustStore::load(17,anchor.port()),
          "printer trust interrupted anchor-first commit fails closed");
    check(NvsPrinterTrustStore::replace(disabled,next,anchor.port(),1000000,true)==C::refused,
          "printer trust no retry from stale predecessor");
    store.fail_commit=false;
    check(!store.live&&store.ro+store.rw==store.closes,"printer trust NVS handles closed");
    printer_trust_nvs_test_store=nullptr;wifi_nvs_test_store=nullptr;
}
void bound_sealed_wifi_writer_tests(){
    using namespace thm::qualification;
    using R=SealedWifiCommit;
    struct Fixture{unsigned derives{},grants{},kind{};WifiProfileRecord selected{1,10};WifiNvsTestStore profile{};};
    for(unsigned kind=0;kind<7;++kind){
        Fixture f;f.kind=kind;
        SealedWifiNvsTestStore store;store.allow_write=true;sealed_wifi_nvs_test_store=&store;
        wifi_nvs_test_store=&f.profile;
        if(kind==4)f.profile.saved[19]=11;
        if(kind==5)f.profile.missing=true;
        const WifiHardwareKeyPort hardware{&f,[](void*) noexcept{return true;},
            [](void* p,WifiKeyContext const& input,WifiDeviceKey& out) noexcept{
                auto& x=*static_cast<Fixture*>(p);++x.derives;out.fill(42);
                return input==wifi_key_context(17)&&x.kind!=2;}};
        const WifiKeyReleaseAuthority release{&f,[](void* p,std::uint64_t domain,
            WifiProfileRecord selected,NetworkTick) noexcept{
                auto& x=*static_cast<Fixture*>(p);
                return domain==17&&selected==x.selected&&x.kind!=3;}};
        const SealedWifiWriteAuthority flash{&f,[](void* p,std::uint64_t domain,
            WifiProfileRecord selected,NetworkTick) noexcept{
                auto& x=*static_cast<Fixture*>(p);++x.grants;
                if(x.kind==6)x.profile.saved[19]=11;
                return domain==17&&selected==x.selected&&x.kind!=1;}};
        const EntropyAuthorityPort entropy{&f,[](void const*) noexcept -> std::uint64_t{return 1;}};
        NvsWifiProfileAuthority selected_profile(17,release,flash);
        WifiDeviceKeyOwner key_owner(17,hardware,selected_profile.key());
        BoundSealedWifiWriter writer(key_owner.source(),entropy,selected_profile.flash());
        constexpr std::array<std::uint8_t,2> ssid{'T','H'};
        constexpr std::array<std::uint8_t,8> password{'x','x','x','x','x','x','x','x'};
        check(writer.commit({},f.selected,{},ssid,password,5000000,false)==R::refused&&
              !f.grants&&!f.derives&&!store.opens,"bound writer unapproved inert");
        const auto result=writer.commit({},f.selected,{},ssid,password,5000000,true);
        check(result==(kind==0?R::committed:R::refused)&&
              f.derives==((kind==0||kind==2)?1U:0U)&&store.writes==(kind==0?1U:0U)&&
              !store.live&&!f.profile.live&&!f.profile.rw&&!f.profile.writes&&
              writer.commit({},f.selected,{},ssid,password,5000000,true)==R::refused,
              "bound writer exact durable selection and independent grants required, one attempt");
        if(kind==4||kind==5)check(!f.grants&&!f.derives&&!store.opens,"stale or unavailable profile denied before grant");
        if(kind==6)check(f.grants==1&&!f.derives&&!store.opens,"profile drift during grant denied before key release");
        if(kind==0){
            const auto first=store.record;
            const auto prior=f.selected;f.selected={2,20};
            auto changed=password;changed[0]='y';
            BoundSealedWifiWriter stale(key_owner.source(),entropy,selected_profile.flash());
            check(stale.commit(prior,f.selected,first,ssid,changed,5000000,true)==R::refused&&
                  store.writes==1&&store.record==first,"cannot advance secret before durable profile selection");
            f.profile.saved[11]=2;f.profile.saved[19]=20;
            // A reboot between profile selection and secret update leaves
            // the old ciphertext. No previous caller snapshot is required.
            const auto opens=store.opens;
            BoundSealedWifiWriter update(key_owner.source(),entropy,selected_profile.flash());
            check(update.recover(f.selected,ssid,changed,5000000,false)==R::refused&&store.opens==opens,
                  "recovery requires explicit local approval");
            store.record.back()^=1;
            BoundSealedWifiWriter corrupt(key_owner.source(),entropy,selected_profile.flash());
            check(corrupt.recover(f.selected,ssid,changed,5000000,true)==R::refused&&store.writes==1,
                  "authenticated predecessor required, corrupted record not overwritten");
            store.record=first;store.missing=true;
            BoundSealedWifiWriter missing(key_owner.source(),entropy,selected_profile.flash());
            check(missing.recover(f.selected,ssid,changed,5000000,true)==R::refused&&store.writes==1,
                  "missing record cannot become an implicit zero marker");
            store.missing=false;
            check(update.recover(f.selected,ssid,changed,5000000,true)==R::committed&&
                  store.writes==2&&store.commits==2&&store.record!=first,
                  "explicit recovery authenticates durable predecessor and seals fresh credentials");
            const auto second=store.record;
            BoundSealedWifiWriter again(key_owner.source(),entropy,selected_profile.flash());
            BoundSealedWifiWriter conflict(key_owner.source(),entropy,selected_profile.flash());
            check(again.recover(f.selected,ssid,changed,5000000,true)==R::committed&&
                  conflict.recover(f.selected,ssid,password,5000000,true)==R::refused&&
                  store.writes==2&&store.record==second,
                  "postcommit recovery idempotent, same-generation credential change refused");
            f.selected=prior;f.profile.saved[11]=1;f.profile.saved[19]=10;
            BoundSealedWifiWriter future(key_owner.source(),entropy,selected_profile.flash());
            check(future.recover(f.selected,ssid,password,5000000,true)==R::refused&&
                  store.writes==2&&store.record==second,
                  "future sealed generation cannot overwrite under an older selected profile");
            f.selected={2,20};f.profile.saved[11]=2;f.profile.saved[19]=20;
            WifiDeviceKey key{};
            const auto source=key_owner.source();const auto now=platform_monotonic_tick();
            StationCredentials out{};
            check(now&&!source.resolve(source.context,17,prior,*now+1000000,key)&&
                  source.resolve(source.context,17,f.selected,*now+1000000,key)&&
                  !read_sealed_wifi_credentials(17,prior,key,out)&&
                  read_sealed_wifi_credentials(17,f.selected,key,out)&&out.password[0]=='y',
                  "old generation denied and new generation readable through same authority");
            sodium_memzero(key.data(),key.size());sodium_memzero(&out,sizeof(out));
        }
        sealed_wifi_nvs_test_store=nullptr;wifi_nvs_test_store=nullptr;
    }
}
void sealed_wifi_writer_tests(){
    using namespace thm::qualification;
    using R=SealedWifiCommit;
    constexpr SealedWifiCredentialKey key{1};
    constexpr std::array<std::uint8_t,2> ssid{'T','H'};
    constexpr std::array<std::uint8_t,8> password{'x','x','x','x','x','x','x','x'};
    struct Authority{unsigned calls{};unsigned deny{};bool entropy_ok{true};};
    for(unsigned kind=0;kind<9;++kind){
        SealedWifiNvsTestStore store;store.allow_write=true;sealed_wifi_nvs_test_store=&store;
        Authority a;
        const SealedWifiWriteAuthority authority{&a,[](void* p,std::uint64_t domain,WifiProfileRecord profile,NetworkTick) noexcept{
            auto& f=*static_cast<Authority*>(p);++f.calls;
            return domain==17&&profile==WifiProfileRecord{1,10}&&f.calls!=f.deny;}};
        const EntropyAuthorityPort entropy{&a,[](void const* p) noexcept -> std::uint64_t{
            return static_cast<Authority const*>(p)->entropy_ok?1:0;}};
        if(kind==1)a.deny=1;
        if(kind==2)a.entropy_ok=false;
        if(kind==3)store.drift_on_rw=true;
        if(kind==4)store.fail_commit=true;
        if(kind==5)store.false_ack=true;
        if(kind==6)store.close_drift=true;
        if(kind==7)a.deny=3;
        if(kind==8)a.deny=4;
        SealedWifiWriter writer;
        check(writer.commit(17,{},{1,10},{},key,ssid,password,entropy,authority,5000000,false)==R::refused&&
              !store.opens,"unapproved encrypted provisioning inert");
        const auto result=writer.commit(17,{},{1,10},{},key,ssid,password,entropy,authority,5000000,true);
        const auto want=kind==0?R::committed:(kind>=4&&kind<=6)||kind==8?R::unknown:R::refused;
        check(result==want&&!store.live&&store.writes==((kind==0||(kind>=4&&kind<=6)||kind==8)?1U:0U)&&
              writer.commit(17,{},{1,10},{},key,ssid,password,entropy,authority,5000000,true)==R::refused,
              "sealed writer exact authority and compare-before-write, uncertainty terminal");
        if(kind==0){
            StationCredentials output{};
            check(read_sealed_wifi_credentials(17,{1,10},key,output)&&output.ssid_size==2&&
                  output.password_size==8&&std::equal(password.begin(),password.end(),output.password.begin()),
                  "actual writer output decrypts through restore reader");
            sodium_memzero(&output,sizeof(output));
            SealedWifiWriter same,changed;
            auto new_password=password;new_password[0]='y';
            check(same.commit(17,{1,10},{1,10},store.record,key,ssid,password,entropy,authority,5000000,true)==R::committed&&
                  changed.commit(17,{1,10},{1,10},store.record,key,ssid,new_password,entropy,authority,5000000,true)==R::refused&&
                  store.writes==1&&store.commits==1,"same generation exact credentials idempotent, replacement refused");
        }
        sealed_wifi_nvs_test_store=nullptr;
    }
}
void application_nvs_wifi_tests(){
    using namespace thm::qualification;
    using W=WifiSetupResult;
    struct Fixture {
        WifiNvsTestStore storage;
        NetworkStatusOwner wifi{10000000};
        std::optional<WifiSetupRequest> active{};
        std::optional<WifiTrialEvidence> evidence{};
        unsigned starts{},finishes{},aborts{};
        bool stage_ok{true},finish_ok{true},abort_ok{true};
        Fixture(){wifi_nvs_test_store=&storage;}
        ~Fixture(){wifi_nvs_test_store=nullptr;}
        WifiTrialDriver driver() noexcept {
            return {this,
                [](void* p,WifiSetupRequest const& r) noexcept {
                    auto& f=*static_cast<Fixture*>(p);++f.starts;f.active=r;return f.stage_ok;
                },
                [](void* p) noexcept{return static_cast<Fixture*>(p)->evidence;},
                [](void* p,WifiSetupRequest const& r) noexcept {
                    auto& f=*static_cast<Fixture*>(p);++f.finishes;
                    if(f.active!=r||!f.finish_ok)return false;
                    f.active.reset();return true;
                },
                [](void* p,WifiSetupRequest const& r) noexcept {
                    auto& f=*static_cast<Fixture*>(p);++f.aborts;
                    if(f.active!=r||!f.abort_ok)return false;
                    f.active.reset();return true;
                }};
        }
        WifiSetupApproval approval() noexcept {
            return {this,[](void*,WifiSetupAction,WifiSetupRequest const&,NetworkTick) noexcept{return true;}};
        }
    };
    {
        Fixture f;NvsWifiProfileBackend backend(f.driver());
        const auto admitted=!backend.open_existing(false)&&f.storage.ro==0&&backend.open_existing(true)&&
              f.storage.ro==1&&f.storage.rw==1&&f.storage.writes==0;
        check(admitted,"NVS Wi-Fi existing-only admission");
        // Diagnose admission separately rather than aborting the complete
        // native suite on an absent staged request after this check fails.
        if(!admitted)return;
        const auto initial=backend.backend();
        check(initial.read(initial.context)==WifiProfileRecord{1,10},
              "mutable NVS buffer decodes complete 64-bit fields");
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},
            {backend.backend(),f.approval(),f.wifi.port(),5000000,1000000});
        const auto before=platform_monotonic_tick();if(!before)::thm::qualification::test_diagnostic::abort_at();
        check(f.wifi.submit({{1,1},1,*before,LinkPhase::addressed},before)&&
              app.begin_wifi_setup(1,1,20,5000000,true)==W::testing&&f.storage.writes==0&&f.active,
              "stage does not persist credentials or selected profile");
        const auto now=platform_monotonic_tick();if(!now)::thm::qualification::test_diagnostic::abort_at();
        if(!f.active)return;
        f.evidence=WifiTrialEvidence{*f.active,{2,1},*now};
        check(f.wifi.submit({{2,1},1,*now,LinkPhase::addressed},now)&&
              app.confirm_wifi_setup(1,true)==W::committed&&f.storage.saved[11]==2&&
              f.storage.saved[19]==20&&f.storage.writes==1&&f.storage.commits==1&&f.finishes==1&&!f.active&&
              f.storage.ro==2&&f.storage.rw==2,
              "root durable opaque reference after exact live trial");
        app.close();backend.close();
        NvsWifiProfileBackend reopened(f.driver());const auto port=reopened.backend();
        check(reopened.open_existing(true)&&port.read(port.context)==WifiProfileRecord{2,20}&&
              f.storage.writes==1,"explicit reopen retains exact selected reference");
    }
    for(unsigned kind=0;kind<3;++kind){
        const bool restore=kind!=0;
        Fixture f;
        StationCredentialSlot slot;
        // Native radio/lifecycle doubles only. The real event queue
        // supplies the historical receipt and the exact same network port.
        StationEventQueue events(10000000);
        StationTrialDriver trial(slot.port(),
            {&f,[](void* p,StationCredentials const& secret,NetworkTick,NetworkTick) noexcept {
                auto& v=*static_cast<Fixture*>(p);++v.starts;
                return secret.ssid_size==2&&secret.ssid[0]=='T'&&secret.ssid[1]=='H'&&
                    secret.password_size==8&&secret.password[7]=='x';
            },[](void* p) noexcept {++static_cast<Fixture*>(p)->aborts;return true;}},
            {&events,[](void*,WifiSetupRequest const&) noexcept{return true;},
             [](void* p) noexcept{return static_cast<StationEventQueue*>(p)->trial_evidence();},
             [](void* p,WifiSetupRequest const&) noexcept{
                 (void)static_cast<StationEventQueue*>(p)->enqueue(StationEvent::stream_lost,{});
                 return true;
             },[](void* p,WifiSetupRequest const& r,std::span<std::uint8_t const> ssid,NetworkTick tick) noexcept{
                 return static_cast<StationEventQueue*>(p)->arm_trial(r,ssid,tick);
             }});
        NvsWifiProfileBackend backend(trial.port());
        check(backend.open_existing(true),"local input real profile backend");
        struct KeyAuthority {SealedWifiCredentialKey key{1};unsigned calls{},derives{};bool deny{};};
        KeyAuthority key_authority;
        const WifiKeyReleaseAuthority release{&key_authority,[](void* p,std::uint64_t domain,
            WifiProfileRecord selected,NetworkTick deadline) noexcept{
            auto& a=*static_cast<KeyAuthority*>(p);++a.calls;
            const auto now=platform_monotonic_tick();
            return !a.deny&&domain==17&&selected==WifiProfileRecord{1,10}&&now&&*now<deadline;
        }};
        const WifiHardwareKeyPort hardware{&key_authority,[](void*) noexcept{return true;},
            [](void* p,WifiKeyContext const& context,WifiDeviceKey& output) noexcept{
                auto& a=*static_cast<KeyAuthority*>(p);++a.derives;output=a.key;
                return context==wifi_key_context(17);
            }};
        NvsWifiProfileAuthority durable_authority(17,release,{});
        WifiDeviceKeyOwner key_owner(17,hardware,durable_authority.key());
        const auto stored=key_owner.source();
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},
            {backend.backend(),f.approval(),events.port(),5000000,1000000,&slot,kind==2?stored:WifiStoredCredentialSource{}});
        constexpr std::array<std::uint8_t,2> ssid{'T','H'};
        constexpr std::array<std::uint8_t,8> password{'x','x','x','x','x','x','x','x'};
        const auto before=platform_monotonic_tick();if(!before)::thm::qualification::test_diagnostic::abort_at();
        check(!events.port().current(before)&&!events.trial_evidence(),"fresh first-connect event fixture");
        const pa::AdvisoryConfig config{{pa::PrinterProvider::prusa,11,22},true,true,false,10000000,0,0};
        check(!app.select_printer(events.port(),config)&&
              app.begin_wifi_setup(1,1,20,5000000,true)==W::refused&&
              app.begin_local_wifi_setup(1,1,20,5000000,ssid,password,false)==W::refused&&f.starts==0,
              "no preapproval network or raw local credential bypass");
        const auto selected=restore?10U:20U;
        auto started=W::refused;
        if(kind==2){
            // Synthetic key and credential fixture only; no product secret.
            SealedWifiNvsTestStore sealed;
            SealedWifiCredentialKey test_key{1};
            const auto header=sealed_wifi_header(17,{1,10});
            std::copy(header.begin(),header.end(),sealed.record.begin());
            sealed.record[32]=1;
            std::array<std::uint8_t,98> plain{};plain[0]=2;plain[1]=8;
            std::copy(ssid.begin(),ssid.end(),plain.begin()+2);
            std::copy(password.begin(),password.end(),plain.begin()+34);
            unsigned long long length{};
            if(crypto_aead_xchacha20poly1305_ietf_encrypt(sealed.record.data()+56,&length,
                plain.data(),plain.size(),header.data(),header.size(),nullptr,
                sealed.record.data()+32,test_key.data())!=0||length!=114)::thm::qualification::test_diagnostic::abort_at();
            sodium_memzero(plain.data(),plain.size());
            sealed_wifi_nvs_test_store=&sealed;
            check(app.begin_selected_wifi_restore(1,5000000,false)==W::refused&&
                  !key_authority.calls&&!sealed.opens&&!f.starts,"stored credential requires explicit local approval");
            f.storage.missing=true;
            check(app.begin_selected_wifi_restore(1,5000000,true)==W::refused&&
                  !key_authority.calls&&!key_authority.derives&&!sealed.opens&&!f.starts,
                  "missing durable selection cannot release key or start radio");
            f.storage.missing=false;
            key_authority.deny=true;
            check(app.begin_stored_wifi_restore(1,1,10,5000000,true)==W::refused&&
                  key_authority.calls==1&&!key_authority.derives&&!sealed.opens&&!f.starts,
                  "key authority refusal before secret NVS or radio");
            key_authority.deny=false;
            check(app.begin_stored_wifi_restore(1,2,10,5000000,true)==W::refused&&
                  app.begin_stored_wifi_restore(1,1,11,5000000,true)==W::refused&&!sealed.opens&&!f.starts,
                  "key authority bound to exact selected generation and profile");
            key_authority.key={};
            check(app.begin_stored_wifi_restore(1,1,10,5000000,true)==W::refused&&!sealed.opens&&!f.starts,
                  "zero key refused before storage");
            key_authority.key={2};
            check(app.begin_stored_wifi_restore(1,1,10,5000000,true)==W::refused&&!f.starts,
                  "wrong key refused");
            key_authority.key=test_key;
            sealed.record[15]^=1;
            check(app.begin_stored_wifi_restore(1,1,10,5000000,true)==W::refused&&!f.starts,
                  "foreign device-domain ciphertext refused");
            sealed.record[15]^=1;
            sealed.short_read=true;
            check(app.begin_stored_wifi_restore(1,1,10,5000000,true)==W::refused&&!f.starts,
                  "short encrypted record refused");
            sealed.short_read=false;sealed.record.back()^=1;
            check(app.begin_stored_wifi_restore(1,1,10,5000000,true)==W::refused&&!f.starts,
                  "tampered authentication tag refused");
            sealed.record.back()^=1;
            using S=WifiRestoreRecordState;
            const auto original=sealed.record;
            const auto calls=key_authority.calls,derives=key_authority.derives,opens=sealed.opens;
            check(app.inspect_wifi_restore(false)==S::refused&&sealed.opens==opens,
                  "unapproved local diagnostic does not read secret storage");
            f.storage.missing=true;
            check(app.inspect_wifi_restore(true)==S::selection_unavailable&&sealed.opens==opens,
                  "diagnostic distinguishes unavailable selection");
            f.storage.missing=false;sealed.short_read=true;
            check(app.inspect_wifi_restore(true)==S::record_unavailable,"diagnostic short or missing record");
            sealed.short_read=false;sealed.record={};
            check(app.inspect_wifi_restore(true)==S::empty_slot,"diagnostic explicit empty slot");
            sealed.record=original;sealed.record[15]^=1;
            check(app.inspect_wifi_restore(true)==S::malformed_or_foreign,"diagnostic foreign header");
            sealed.record=original;sealed.record[32]=0;
            check(app.inspect_wifi_restore(true)==S::malformed_or_foreign,"diagnostic invalid nonce");
            sealed.record=original;sealed.record[23]=2;
            check(app.inspect_wifi_restore(true)==S::future_header_unverified,"diagnostic future generation hint");
            sealed.record=original;sealed.record[31]=11;
            check(app.inspect_wifi_restore(true)==S::conflicting_header_unverified,"diagnostic conflicting profile hint");
            sealed.record=original;f.storage.saved[11]=2;
            check(app.inspect_wifi_restore(true)==S::older_header_unverified,"diagnostic interrupted profile transition hint");
            f.storage.saved[11]=1;sealed.record.back()^=1;
            check(app.inspect_wifi_restore(true)==S::matching_header_unverified&&
                  key_authority.calls==calls&&key_authority.derives==derives&&!f.starts&&!f.storage.writes&&
                  !sealed.writes&&!sealed.live&&!f.storage.nested_ro,
                  "even tampered tag only matches unverified header; diagnostic never releases key or writes");
            sealed.record=original;
            started=app.begin_selected_wifi_restore(1,5000000,true);
            check(!sealed.live&&sealed.opens==sealed.closes&&!f.storage.writes&&
                  !f.storage.nested_ro&&f.storage.live==6&&key_authority.derives>0,
                  "selected profile restore through real durable authority and key owner; read-only handles closed");
            sealed_wifi_nvs_test_store=nullptr;
        }else{
            check(app.begin_selected_wifi_restore(1,5000000,true)==W::refused&&!key_authority.calls&&!f.starts,
                  "unconfigured key source cannot restore stored credentials");
            started=restore?app.begin_local_wifi_restore(1,1,selected,5000000,ssid,password,true):
                app.begin_local_wifi_setup(1,1,selected,5000000,ssid,password,true);
        }
        check(started==W::testing&&f.starts==1&&f.storage.writes==0&&!app.select_printer(events.port(),config),
              "explicit local input reaches real driver once without durable write");
        StationCredentials out{};const auto port=slot.port();
        check(!port.resolve(port.context,selected,out)&&!out.password_size,
              "slot consumed before trial approval");
        const auto event=platform_monotonic_tick();if(!event)::thm::qualification::test_diagnostic::abort_at();
        check(events.enqueue_association(ssid,event)&&events.enqueue(StationEvent::ipv4_ready,event)&&
              !events.trial_evidence()&&
              app.confirm_wifi_setup(1,true)==W::committed&&f.storage.writes==(restore?0U:1U)&&
              f.storage.commits==(restore?0U:1U)&&f.storage.saved[11]==(restore?1U:2U)&&
              events.trial_evidence()&&events.trial_evidence()->observed_at==*event&&
              events.trial_evidence()->request.restore_existing==restore&&
              f.storage.saved[19]==selected&&app.select_printer(events.port(),config)&&
              app.begin_local_wifi_setup(2,2,30,5000000,ssid,password,true)==W::refused&&
              f.starts==1&&f.aborts==0,
              "exact local input to durable profile and gated printer; no credential replay");
    }
    {
        Fixture f;StationCredentialSlot slot;NvsWifiProfileBackend backend(f.driver());
        check(backend.open_existing(true),"refusal before stage fixture");
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},
            {backend.backend(),f.approval(),f.wifi.port(),5000000,1000000,&slot});
        constexpr std::array<std::uint8_t,2> ssid{'T','H'};
        constexpr std::array<std::uint8_t,8> password{'x','x','x','x','x','x','x','x'};
        const auto port=slot.port();StationCredentials out{};
        auto malformed=password;malformed[2]=0;
        check(app.begin_local_wifi_setup(1,1,20,5000000,ssid,malformed,true)==W::refused&&
              !f.starts&&!f.storage.writes&&!port.resolve(port.context,20,out),
              "invalid local input never consumes slot or reaches stage");
        check(app.begin_local_wifi_setup(1,99,20,5000000,ssid,password,true)==W::refused&&
              f.starts==0&&f.storage.writes==0&&!port.resolve(port.context,20,out)&&!out.password_size,
              "unused credential wiped on pre-stage rejection");
        check(app.begin_local_wifi_setup(1,1,20,5000000,ssid,password,true)==W::testing&&
              f.starts==1&&!f.storage.writes&&app.cancel_wifi_setup(1)==W::canceled&&f.aborts==1&&
              app.begin_local_wifi_setup(2,1,30,5000000,ssid,password,true)==W::refused&&f.starts==1,
              "corrected explicit input reaches stage once, actual attempt cannot be repeated");
    }
    for(unsigned kind=0;kind<3;++kind){
        Fixture f;NvsWifiProfileBackend backend(f.driver());
        check(backend.open_existing(true),"restore fault fixture");
        WifiSetupOwner owner(backend.backend(),f.approval(),f.wifi.port(),10);
        const WifiSetupRequest request{1,1,kind==0?20U:10U,10,true};
        if(kind==0){
            check(owner.start(request,0)==W::refused&&!f.starts&&!f.storage.writes,"restore cannot change selected profile");
            continue;
        }
        check(owner.start(request,0)==W::testing&&f.active==request,"restore requires new trial");
        f.evidence=WifiTrialEvidence{request,{2,1},1};
        if(kind==1)f.storage.saved[19]=11;
        if(kind==2)f.finish_ok=false;
        check(f.wifi.submit({{2,1},1,1,LinkPhase::addressed},1)&&
              owner.confirm(1,1)==W::unknown&&!owner.committed_identity()&&!f.storage.writes&&
              !f.storage.commits&&f.aborts==1,"changed profile or uncertain restore finalization never admits network");
    }
    for(unsigned kind=0;kind<3;++kind){
        Fixture f;NvsWifiProfileBackend backend(f.driver());
        if(kind==0)f.storage.missing=true;
        if(kind==1)f.storage.saved[0]=0;
        if(kind==2)f.storage.changed_on_rw=true;
        check(!backend.open_existing(true)&&f.storage.rw==(kind==2?1U:0U)&&
              f.storage.writes==0&&!f.storage.live&&!backend.open_existing(true),
              "missing malformed or changed record cannot create or retry");
    }
    for(unsigned kind=0;kind<7;++kind){
        Fixture f;NvsWifiProfileBackend backend(f.driver());
        check(backend.open_existing(true),"fresh confirmation fixture");
        WifiSetupOwner owner(backend.backend(),f.approval(),f.wifi.port(),20,10);
        const WifiSetupRequest request{1,1,20,20};
        check(owner.start(request,0)==W::testing&&f.active==request,"async trial before confirmation");
        f.evidence=WifiTrialEvidence{request,{2,1},1};
        check(f.wifi.submit({{2,1},1,1,LinkPhase::addressed},1),"original event before confirmation");
        struct ConfirmClock{Fixture* f;unsigned kind;};
        ConfirmClock clock{&f,kind};
        const WifiSetupConfirmClock fresh{&clock,[](void* p) noexcept -> std::optional<NetworkTick>{
            auto& x=*static_cast<ConfirmClock*>(p);auto& f=*x.f;
            if(x.kind==1)return 20;
            if(!f.storage.writes)return 1;
            switch(x.kind){
            case 2:return 20;
            case 3:return 0;
            case 4:return 12;
            case 5:return {};
            case 6:
                (void)f.wifi.submit({{3,1},1,2,LinkPhase::addressed},2);
                return 2;
            default:return 2;
            }
        }};
        check(owner.confirm(1,1,fresh)==(kind==0?W::committed:W::unknown)&&
              owner.committed_identity().has_value()==(kind==0)&&
              f.storage.writes==(kind==1?0U:1U)&&f.storage.commits==(kind==1?0U:1U)&&
              f.finishes==(kind==1?0U:1U)&&f.aborts==(kind==1?1U:0U),
              "fresh confirmation denies late, regressed, lost or stale admission without undoing committed storage");
        if(kind!=0)check(owner.start({2,2,30,20},2)==W::unknown,"failed fresh admission terminal");
    }
    for(unsigned kind=0;kind<7;++kind){
        Fixture f;
        struct Clock{Fixture* f;unsigned kind;};
        Clock clock{&f,kind};
        NvsWifiProfileBackend backend(f.driver(),&clock,[](void* p) noexcept -> std::optional<NetworkTick>{
            auto& x=*static_cast<Clock*>(p);auto& f=*x.f;
            if(x.kind==1)return 20;
            if(x.kind==2&&f.storage.writes)return 20;
            if(x.kind==3&&f.storage.commits)return 20;
            if(x.kind==4&&f.storage.rw>1)return 20;
            if(x.kind==5&&f.finishes)return {};
            if(x.kind==6&&f.storage.writes)return 9;
            return 10;
        });
        check(backend.open_existing(true),"profile deadline fixture");
        WifiSetupOwner owner(backend.backend(),f.approval(),f.wifi.port(),20);
        const bool restore=kind==4;
        const WifiSetupRequest request{1,1,restore?10U:20U,20,restore};
        check(owner.start(request,0)==W::testing&&f.active==request,"exact trial before deadline fault");
        f.evidence=WifiTrialEvidence{request,{2,1},1};
        check(f.wifi.submit({{2,1},1,1,LinkPhase::addressed},1)&&
              owner.confirm(1,1)==(kind==0?W::committed:W::unknown)&&
              owner.committed_identity().has_value()==(kind==0)&&
              f.storage.writes==((kind==1||kind==4)?0U:1U)&&
              f.storage.commits==((kind==0||kind==3||kind==5)?1U:0U)&&
              f.finishes==((kind==0||kind==5)?1U:0U)&&
              f.aborts==((kind==0||kind==5)?0U:1U)&&
              (kind==0||!f.storage.live),
              "profile commit deadline: no late mutation or live admission, exact cleanup");
        if(kind!=0)check(owner.start({2,2,30,20},1)==W::unknown,
              "deadline uncertainty terminal, no retry");
    }
    for(unsigned kind=0;kind<6;++kind){
        Fixture f;NvsWifiProfileBackend backend(f.driver());
        check(backend.open_existing(true),"NVS transaction failure fixture");
        WifiSetupOwner owner(backend.backend(),f.approval(),f.wifi.port(),10);
        const WifiSetupRequest request{1,1,20,10};
        f.stage_ok=kind!=0;
        check(f.wifi.submit({{1,1},1,0,LinkPhase::addressed},0)&&
              owner.start(request,0)==(kind==0?W::canceled:W::testing),"stage/partial stage cleanup");
        if(kind==0){
            check(f.aborts==1&&!f.active&&f.storage.writes==0,"partial stage cleans without storage mutation");
            continue;
        }
        f.evidence=WifiTrialEvidence{request,{2,1},1};
        f.storage.fail_commit=kind==1;f.storage.false_ack=kind==2;f.finish_ok=kind!=3;
        f.storage.close_drift=kind==4;f.storage.reopen_missing=kind==5;
        check(f.wifi.submit({{2,1},1,1,LinkPhase::addressed},1)&&
              owner.confirm(1,1)==W::unknown&&f.storage.writes==1&&f.storage.commits==1&&
              !f.storage.live&&owner.start({2,2,30,9},1)==W::unknown&&f.storage.writes==1&&
              f.aborts==1&&!f.active&&f.storage.saved[19]==(kind==4?21U:kind==3||kind==5?20U:10U)&&
              f.finishes==(kind==3?1U:0U),
              "ambiguous write or finalization quiesces exact trial once without compensating write");
        backend.close();
        check(f.aborts==1&&f.storage.writes==1,"terminal close never repeats trial cleanup or write");
    }
}
void application_wifi_setup_tests(){
    using namespace thm::qualification;
    using R=WifiSetupResult;
    struct Fixture {
        WifiProfileRecord record{1,10};
        std::optional<WifiSetupRequest> staged{};
        std::optional<WifiTrialEvidence> evidence{};
        NetworkIdentity id{1,1};
        unsigned starts{},commits{},aborts{},network_reads{};
        bool allow{true},abort_ok{true},trial_ready{},change_on_commit{},asynchronous_trial{},network_missing{};
        CandidateWifiSetup ports() noexcept {
            return {{this,
                [](void* p) noexcept -> std::optional<WifiProfileRecord>{return static_cast<Fixture*>(p)->record;},
                [](void* p,WifiSetupRequest const& r) noexcept {
                    auto& f=*static_cast<Fixture*>(p);++f.starts;f.staged=r;return true;
                },
                [](void* p) noexcept {return static_cast<Fixture*>(p)->evidence;},
                [](void* p,WifiSetupRequest const& r,WifiProfileRecord old,WifiProfileRecord next) noexcept {
                    auto& f=*static_cast<Fixture*>(p);
                    if(f.staged!=r||f.record!=old)return false;
                    ++f.commits;f.record=next;f.staged.reset();
                    if(f.change_on_commit)f.id={3,1};
                    return true;
                },
                [](void* p,WifiSetupRequest const&) noexcept {
                    auto& f=*static_cast<Fixture*>(p);++f.aborts;
                    if(f.abort_ok)f.staged.reset();
                    return f.abort_ok;
                }},
                {this,[](void* p,WifiSetupAction action,WifiSetupRequest const& r,NetworkTick now) noexcept {
                    auto& f=*static_cast<Fixture*>(p);
                    // Explicit synthetic exact-tick evidence, not a claim
                    // that an asynchronous SDK event has this timestamp.
                    if(action==WifiSetupAction::commit&&f.trial_ready&&!f.asynchronous_trial){
                        f.id={2,1};f.evidence=WifiTrialEvidence{r,f.id,now};
                    }
                    return f.allow;
                }},
                {this,[](void* p,std::optional<NetworkTick> now) noexcept -> std::optional<NetworkStatus>{
                    auto& f=*static_cast<Fixture*>(p);++f.network_reads;
                    if(!now||f.network_missing)return {};
                    const auto observed=f.asynchronous_trial&&f.evidence?f.evidence->observed_at:*now;
                    return NetworkStatus{LinkPhase::addressed,f.id,*now,observed};
                }},10000000};
        }
    };
    const pa::AdvisoryConfig config{{pa::PrinterProvider::prusa,11,22},true,true,false,10000000,0,0};
    {
        // Exercise the actual shared startup, local request and presentation boundaries.
        using B=SelectedBootStatus;
        for(unsigned fault=0;fault<9;++fault){
            SelectedRuntimeRoot selected;
            NetworkOwnerLoop loop(selected,1000,5000);
            std::uint32_t bits=0;unsigned posts=0,turns=0,reports=0;
            auto post=[&](std::uint32_t value) noexcept {
                ++posts;
                if((fault==1&&posts==1)||(fault==3&&posts==2))return false;
                bits|=value;return true;
            };
            auto present=[&](char const* report) noexcept {
                ++reports;
                return fault!=7&&std::string_view{report}==selected_runtime_boot_report;
            };
            unsigned safety_checks=0;
            const auto safety_failures_before=failed;
            const auto safety_check=[&](bool ok,char const* reason){check(ok,reason);++safety_checks;};
            using selected_safety_regression::Phase;
            if(!fault){
                selected_safety_regression::inspect(selected,Phase::missing,safety_check);
                check(!selected.thermal_denial_observed(),"default thermal view is not an evaluated denial");
                check(!selected.thermal_denial_seen(),"initial selected status has no prior denial provenance");
                check(selected.local_web_preview(true,thm::WebMethod::get,false,{}).status()==403&&
                      !selected_web_preview_size(selected)&&
                      !selected_runtime_publish(selected,selected_runtime_boot_report),
                      "unevaluated selected root refuses preview and evaluated report token");
            }
            const auto status=selected_runtime_boot(selected,post,[&]() noexcept {
                ++turns;
                const auto pending=bits;bits=0;
                if((fault==2&&turns==1)||(fault==4&&turns==2)||(fault==5&&turns==3))
                    return NetworkOwnerEventResult{};
                auto event=loop.dispatch_notifications(pending);
                if(fault==6&&turns==3&&event.display)
                    event.display->wifi=WifiConnectionState::admitted;
                // Invalidate the thermal witness after the display result
                // was produced, while logical STOP and owner remain valid.
                if(fault==8&&turns==3)(void)selected.local_stop();
                return event;
            },present);
            constexpr std::array expected{B::ready,B::stop_post_failed,B::stop_not_observed,
                B::display_post_failed,B::initial_turn_invalid,B::presentation_invalid,
                B::presentation_invalid,B::presentation_sink_failed,B::thermal_denial_invalid};
            constexpr std::array<unsigned,9> counts{3,0,1,1,2,3,3,3,3};
            check(status==expected[fault]&&turns==counts[fault]&&selected.inhibited()&&
                  reports==((fault==0||fault==7)?1U:0U),
                  "selected startup bounded and fails closed at each boundary");
            if(!fault){
                selected_safety_regression::inspect(selected,Phase::observed_mock,safety_check);
                check(selected.thermal_denial_observed(),
                      "selected boot executes actual unconfigured thermal denial chain");
                check(capture_status_api(selected,loop,true,thm::WebMethod::get).status()==403,
                      "display event grants no status read");
                std::uint64_t read_id{};
                const auto stage_read=[&]() noexcept {
                    ++read_id;
                    const bool staged=loop.stage_local_read(selected,read_id);
                    const auto read_event=loop.dispatch_notifications(owner_status_read_bit);
                    return staged&&read_event.network.state==NetworkLoopState::waiting;
                };
                const auto read_status=[&](bool approved,thm::WebMethod method) noexcept {
                    if(!stage_read())return SelectedStatusObservation{};
                    return capture_status_api(selected,loop,approved,method,read_id);
                };
                (void)loop.dispatch_notifications(0);
                check(capture_status_api(selected,loop,true,thm::WebMethod::get,1).status()==403,
                      "ordinary quiet owner turn grants no implicit identity");
                (void)loop.dispatch_notifications(owner_status_read_bit);
                check(capture_status_api(selected,loop,true,thm::WebMethod::get,1).status()==403,
                      "naked status notification cannot grant a read");
                check(loop.stage_local_read(selected,++read_id)&&loop.stage_local_read(selected,++read_id),
                      "new explicit identity supersedes pending request");
                (void)loop.dispatch_notifications(owner_status_read_bit);
                check(capture_status_api(selected,loop,true,thm::WebMethod::get,read_id-1).status()==403&&
                      capture_status_api(selected,loop,true,thm::WebMethod::get,read_id).status()==403,
                      "mismatched identity destroys superseding grant");
                check(loop.stage_local_read(selected,++read_id)&&!loop.stage_local_read(selected,read_id),
                      "replayed identity cancels pending work");
                (void)loop.dispatch_notifications(owner_status_read_bit);
                check(capture_status_api(selected,loop,true,thm::WebMethod::get,read_id).status()==403,
                      "cancelled replay cannot be dispatched");
                check(loop.stage_local_read(selected,++read_id),"stage before coalesced work");
                (void)loop.dispatch_notifications(owner_status_read_bit|owner_work_bit);
                (void)loop.dispatch_notifications(owner_status_read_bit);
                check(capture_status_api(selected,loop,true,thm::WebMethod::get,read_id).status()==403,
                      "coalesced work destroys pending status");
                const auto status_get=read_status(true,thm::WebMethod::get);
                check(capture_status_api(selected,loop,true,thm::WebMethod::get,read_id).status()==403,
                      "quiet owner status read is one-use");
                SelectedRuntimeRoot foreign_root;
                NetworkOwnerLoop foreign_loop(foreign_root,1000,5000);
                check(stage_read()&&capture_status_api(foreign_root,loop,true,thm::WebMethod::get,read_id).status()==403&&
                      capture_status_api(selected,foreign_loop,true,thm::WebMethod::get,read_id).status()==403&&
                      capture_status_api(selected,loop,true,thm::WebMethod::head,read_id).status()==200,
                      "foreign owner/root cannot read or consume matching opportunity");
                const auto status_head=read_status(true,thm::WebMethod::head);
                const auto read_request=[&](bool approved,std::string_view wire) noexcept {
                    if(!stage_read())return SelectedStatusObservation{};
                    return capture_status_request(selected,loop,approved,wire,read_id);
                };
                constexpr std::string_view get_wire="GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
                constexpr std::string_view head_wire="HEAD /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
                constexpr std::string_view post_wire="POST /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n";
                const auto wire_get=read_request(true,get_wire);
                const auto wire_head=read_request(true,head_wire);
                check(wire_get.status()==200&&wire_get.body()==status_get.body()&&
                      wire_head.status()==200&&wire_head.body().empty()&&wire_head.content_length()==wire_get.content_length(),
                      "canonical bounded request matches the typed GET and HEAD projection");
                const auto wire_post=read_request(true,post_wire);
                check(wire_post.status()==405&&wire_post.allow()=="GET, HEAD"&&wire_post.body().empty(),
                      "canonical unsupported method cannot publish a representation");
                check(read_request(false,get_wire).status()==403&&read_request(false,post_wire).status()==403,
                      "unapproved local request has no route or method oracle");
                constexpr std::array<std::string_view,10> malformed{{
                    "", "GET /status HTTP/1.1\r\nHost: thermion.local\r\n",
                    "GET /status?x=1 HTTP/1.1\r\nHost: thermion.local\r\n\r\n",
                    "GET / HTTP/1.1\r\nHost: thermion.local\r\n\r\n",
                    "GET /status HTTP/1.1\r\nHost: other.local\r\n\r\n",
                    "GET /status HTTP/1.0\r\nHost: thermion.local\r\n\r\n",
                    "GET /status HTTP/1.1\r\nHost: thermion.local\r\nX: x\r\n\r\n",
                    "GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\nx",
                    "GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\nGET /",
                    "Get /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n"}};
                for(const auto wire:malformed){
                    const auto bad=read_request(true,wire);
                    check(bad.status()==400&&!bad.content_length()&&bad.body().empty()&&
                          capture_status_request(selected,loop,true,get_wire,read_id).status()==403,
                          "malformed complete status envelope refuses and consumes opportunity");
                }
                std::array<char,selected_status_request_limit+1> oversized{};
                check(read_request(true,std::string_view{oversized.data(),oversized.size()}).status()==400,
                      "oversized status request is refused before parsing");
                check(selected.thermal_denial_seen()&&selected_status(selected)==SelectedStatus::mock_denial_observed&&
                      selected_status_report(status_get.projection())==selected_runtime_boot_report,
                      "selected local and web status share evaluated provenance");
                check(status_get.status()==200&&status_get.content_type()=="application/json"&&
                      status_get.cache_control()=="no-store"&&status_get.body().size()==status_get.content_length()&&
                      status_get.content_length()>0&&status_get.content_length()<=512&&
                      status_head.status()==200&&status_head.projection()==status_get.projection()&&
                      status_head.content_length()==status_get.content_length()&&status_head.body().empty(),
                      "bounded GET and HEAD status share exact metadata, HEAD never sends a body");
                check(status_get.body().find("\"temperature\":null")!=std::string_view::npos&&
                      status_get.body().find("\"thermal\":\"mock_denial_observed\"")!=std::string_view::npos&&
                      status_get.body().find("\"preview\":\"static_only\"")!=std::string_view::npos&&
                      status_get.body().find("\"transport\":\"unavailable\"")!=std::string_view::npos&&
                      status_get.body().find("\"physical_acceptance\":\"not_verified\"")!=std::string_view::npos,
                      "observed mock denial is not a measured temperature, live transport or physical acceptance");
                for(const auto& [approved,method,code]:std::array{
                    std::tuple{false,thm::WebMethod::get,403U},std::tuple{false,thm::WebMethod::unsupported,403U},
                    std::tuple{true,thm::WebMethod::unsupported,405U},std::tuple{true,thm::WebMethod::invalid,400U},
                    std::tuple{true,static_cast<thm::WebMethod>(255),400U}}){
                    const auto denied_status=read_status(approved,method);
                    check(denied_status.status()==code&&denied_status.body().empty()&&
                          !denied_status.content_length()&&denied_status.content_type().empty()&&
                          denied_status.cache_control()=="no-store"&&
                          denied_status.allow()==(code==405?"GET, HEAD":""),
                          "denied or invalid status response has no representation");
                }
                check(!selected_runtime_publish(selected,"THERMION incorrect diagnostic report"),
                      "concrete selected sink refuses foreign report before stdout");
                check(!selected_runtime_publish(selected,nullptr)&&selected.owner_available()&&selected.inhibited(),
                      "concrete selected sink refuses null report without changing owner");
                using thm::WebMethod;
                const auto get=selected.local_web_preview(true,WebMethod::get,true,"gzip");
                const auto head=selected.local_web_preview(true,WebMethod::head,false,{});
                check(get.status()==200&&get.send_body()&&get.content_length()>0&&
                      get.content_encoding()=="gzip"&&get.cache_control()=="no-store"&&
                      get.content_type()=="text/html; charset=utf-8"&&
                      get.vary()=="Accept-Encoding"&&selected_web_preview_size(selected)==get.content_length(),
                      "selected root offers original static local preview metadata only");
                check(head.status()==200&&!head.send_body()&&head.content_length()==get.content_length()&&
                      head.chunk(0,512).empty(),"selected local HEAD does not expose body");
                std::size_t offset=0;
                while(offset<get.content_length()){
                    const auto chunk=get.chunk(offset,1024);
                    const auto remaining=get.content_length()-offset;
                    const auto expected=remaining<512?remaining:512;
                    if(chunk.size()!=expected)break;
                    if(!offset)check(chunk.size()>=2&&chunk[0]==0x1f&&chunk[1]==0x8b,
                                     "selected local preview begins with gzip");
                    offset+=chunk.size();
                }
                check(offset==get.content_length()&&get.chunk(offset,1).empty(),
                      "selected local preview exact bounded asset chunks");
                for(const auto& refused:{selected.local_web_preview(false,WebMethod::get,false,{}),
                    selected.local_web_preview(true,WebMethod::get,true,"identity"),
                    selected.local_web_preview(true,WebMethod::get,true,"gzip;q=2"),
                    selected.local_web_preview(true,WebMethod::unsupported,false,{})}){
                    check(refused.status()!=200&&!refused.send_body()&&!refused.content_length()&&
                          refused.chunk(0,512).empty(),"selected rejected preview exposes no body");
                }
                check(selected.local_web_preview(false,WebMethod::get,false,{}).status()==403&&
                      selected.local_web_preview(true,WebMethod::get,true,"identity").status()==406&&
                      selected.local_web_preview(true,WebMethod::get,true,"gzip;q=2").status()==400&&
                      selected.local_web_preview(true,WebMethod::unsupported,false,{}).status()==405,
                      "selected preview preserves exact existing response policy");
                const auto idle=loop.dispatch_notifications(0);
                check(idle.network.state==NetworkLoopState::waiting&&selected_runtime_event_ok(idle),
                      "selected startup leaves no polling wake or stale result");
                const auto previous_posts=posts;
                check(!selected_local_request(static_cast<SelectedLocalRequest>(255),post)&&
                      posts==previous_posts&&bits==0,"unknown local request cannot post any bit");
                check(selected_local_request(SelectedLocalRequest::presentation,post)&&bits==owner_display_bit,
                      "typed presentation posts only local display");
                const auto display=loop.dispatch_notifications(bits);bits=0;
                check(display.display&&selected_runtime_event_ok(display)&&
                      selected_runtime_present(selected,display,present)==SelectedPresentationStatus::presented&&reports==2,
                      "explicit local presentation emits one validated report");
                check(selected_local_request(SelectedLocalRequest::stop,post)&&bits==owner_stop_bit,
                      "typed STOP posts only local stop");
                const auto stop=loop.dispatch_notifications(bits);bits=0;
                safety_check(stop.stop==thm::LocalStopStatus::delivered_mock,"S12 local STOP mock witness");
                check(stop.stop&&selected_runtime_event_ok(stop)&&reports==2,
                      "local STOP never emits a presentation");
                check(!selected.thermal_denial_observed(),
                      "local STOP clears prior thermal evaluation");
                check(capture_status_api(selected,loop,true,thm::WebMethod::get).status()==403,
                      "STOP invalidates the earlier quiet read opportunity");
                check(capture_status_request(selected,loop,true,"GET /status HTTP/1.1\r\nHost: thermion.local\r\n\r\n").status()==403,
                      "STOP invalidates a bounded request before parsing");
                check(!selected_web_preview_size(selected)&&
                      selected.local_web_preview(true,thm::WebMethod::head,false,{}).status()==403&&
                      !selected_runtime_publish(selected,selected_runtime_boot_report),
                      "subsequent STOP invalidates static preview and stale evaluated token");
                check(selected_local_request(SelectedLocalRequest::presentation,post),
                      "unavailable state can request local presentation without rearm");
                const auto first_after_stop=loop.dispatch_notifications(bits);bits=0;
                const auto missing=loop.dispatch_notifications(0);
                check(first_after_stop.network.state==NetworkLoopState::serviced&&
                      selected_runtime_event_ok(first_after_stop)&&!first_after_stop.display&&
                      selected_runtime_present(selected,missing,[&](char const* token) noexcept {
                          return token==selected_runtime_stale_report;
                      })==SelectedPresentationStatus::presented,
                      "post-STOP presentation explicitly selects stale evidence token");
                const auto status_after_stop=read_status(true,thm::WebMethod::get);
                selected_safety_regression::inspect(selected,Phase::invalidated,safety_check);
                check(selected.thermal_denial_seen()&&status_after_stop.status()==200&&
                      status_after_stop.projection()==SelectedStatus::stale&&
                      selected_status_report(status_after_stop.projection())==selected_runtime_stale_report&&
                      status_after_stop.body().find("\"thermal\":\"stale\"")!=std::string_view::npos&&
                      status_after_stop.body().find("\"preview\":\"unavailable\"")!=std::string_view::npos&&
                      status_after_stop.body().find("mock_denial_observed")==std::string_view::npos&&
                      !selected_runtime_publish(selected,selected_runtime_unavailable_report),
                      "STOP changes fresh report to stale instead of replaying observed or never-observed status");
            }else check(selected.poll_network_turn().wifi==WifiConnectionState::closed,
                        "failed startup retires root");
            selected.close();
            if(!fault){
                selected_safety_regression::inspect(selected,Phase::retired,safety_check);
                if(safety_checks==13&&failed==safety_failures_before)std::puts("THERMION_LOCAL_SAFETY_REGRESSION 13/13 PASS");
                check(!selected.thermal_denial_observed()&&!selected.initialize_thermal_denial(),
                      "retired owner cannot publish or evaluate thermal denial");
                const auto retired=selected.local_web_preview(true,thm::WebMethod::get,false,{});
                check(retired.status()==403&&!retired.content_length()&&retired.chunk(0,512).empty()&&
                      !selected_web_preview_size(selected),"retired owner refuses new local preview");
                const auto closed_status=capture_status_api(selected,loop,true,thm::WebMethod::get);
                check(closed_status.status()==403&&closed_status.body().empty()&&
                      !closed_status.content_length()&&
                      !selected_runtime_publish(selected,selected_runtime_stale_report),
                      "retired root refuses status and stale token");
            }
        }
        // Every field of a disabled projection must be empty, even a
        // zero-valued optional. Contradictory views cannot reach the sink.
        unsigned calls=0;
        auto sink=[&](char const*) noexcept {++calls;return true;};
        using P=SelectedPresentationStatus;
        struct PresentationWitness {
            bool inhibited_state{true},unavailable{true},live{true};
            mutable unsigned provider_reads{};
            bool owner_available() const noexcept{return live;}
            bool inhibited() const noexcept{return inhibited_state;}
            bool providers_unavailable() const noexcept{++provider_reads;return unavailable;}
            bool thermal_denial_observed() const noexcept{return true;}
            bool thermal_denial_seen() const noexcept{return true;}
        } witness;
        NetworkOwnerEventResult valid{};
        valid.network.state=NetworkLoopState::waiting;
        valid.display.emplace();
        check(selected_runtime_present(witness,valid,sink)==P::presented&&calls==1&&
              witness.provider_reads==1,"empty disabled projection and unavailable providers can report");
        for(unsigned field=0;field<15;++field){
            CandidateLocalDisplay d{};
            switch(field){
            case 0:d.enabled=true;break;
            case 1:d.wifi=WifiConnectionState::unconfigured;break;
            case 2:d.printer.provider.emplace();break;
            case 3:d.printer.activity.emplace();break;
            case 4:d.printer.progress_permille=0;break;
            case 5:d.history.status=thm::LocalDisplayStatus::historical;break;
            case 6:d.history.session=0;break;
            case 7:d.history.retained=1;break;
            case 8:d.history.evicted=1;break;
            case 9:d.history.rejected=1;break;
            case 10:d.history.loss_known=true;break;
            case 11:d.history.counters_saturated=true;break;
            case 12:d.history.latest.emplace();break;
            case 13:d.history.capture_age=0;break;
            case 14:d.history.snapshot_evaluated_at=0;break;
            }
            NetworkOwnerEventResult event{};
            event.network.state=NetworkLoopState::waiting;
            event.display=d;
            check(!selected_runtime_event_ok(event)&&selected_runtime_present(witness,event,sink)==P::invalid_event&&
                  calls==1&&witness.provider_reads==1,
                  "contradictory disabled projection never reaches sink");
        }
        witness.unavailable=false;
        check(selected_runtime_present(witness,valid,sink)==P::provider_scope_invalid&&
              calls==1&&witness.provider_reads==2,
              "contradictory provider at publication refuses report");
        witness.inhibited_state=false;
        check(selected_runtime_present(witness,valid,sink)==P::invalid_event&&
              calls==1&&witness.provider_reads==2,
              "non-inhibited owner cannot read provider or publish");
        witness.inhibited_state=true;witness.live=false;
        check(selected_runtime_present(witness,valid,sink)==P::invalid_event&&
              calls==1&&witness.provider_reads==2,
              "retired inhibited owner cannot read provider or publish");
        witness.live=true;
        witness.inhibited_state=true;witness.unavailable=true;
        auto no_display=valid;no_display.display.reset();
        check(selected_runtime_present(witness,no_display,sink)==P::invalid_event&&
              calls==1&&witness.provider_reads==2,
              "waiting without display cannot publish");
        auto coalesced=valid;coalesced.stop=thm::LocalStopStatus::delivered_mock;
        check(selected_runtime_present(witness,coalesced,sink)==P::invalid_event&&
              calls==1&&witness.provider_reads==2,
              "contradictory STOP and display cannot publish");
        auto wake=valid;wake.network.wake=0;
        check(selected_runtime_present(witness,wake,sink)==P::invalid_event&&
              calls==1&&witness.provider_reads==2,
              "even zero-valued wake cannot publish");
        auto reject=[&](char const*) noexcept {++calls;return false;};
        check(selected_runtime_present(witness,valid,reject)==P::sink_failed&&
              calls==2&&witness.provider_reads==3,
              "valid report sink failure remains explicit");
        // Exercise the actual target steady-state decision, including
        // no duplicate close for valid terminal events and fail-closed
        // retirement of contradictory receipts and a failed report sink.
        struct OwnerWitness {
            bool live{true},stopped{true},unavailable{true};
            unsigned closes{},reports{};
            bool owner_available() const noexcept{return live;}
            bool inhibited() const noexcept{return stopped;}
            bool providers_unavailable() const noexcept{return unavailable;}
            bool thermal_denial_observed() const noexcept{return true;}
            bool thermal_denial_seen() const noexcept{return true;}
            void close() noexcept{++closes;live=false;stopped=true;}
        };
        using D=SelectedOwnerDisposition;
        for(const auto terminal:{NetworkLoopState::input_lost,NetworkLoopState::notification_invalid,
            NetworkLoopState::clock_failed}){
            OwnerWitness owner;owner.live=false;
            NetworkOwnerEventResult event{};event.network.state=terminal;
            auto report=[&](char const*) noexcept {++owner.reports;return true;};
            const auto expected=terminal==NetworkLoopState::clock_failed?D::clock_failed:
                (terminal==NetworkLoopState::input_lost?D::input_lost:D::notification_invalid);
            check(selected_runtime_handle_event(owner,event,report)==expected&&!owner.closes&&!owner.reports,
                  "valid terminal event requires no additional close or report");
            event.network.wake=0;
            check(selected_runtime_handle_event(owner,event,report)==D::refused&&owner.closes==1&&!owner.reports,
                  "terminal event with stale wake is refused");
        }
        // A clock fault cannot claim retirement if the owner is still
        // live or inhibition was not established, or carry work receipts.
        for(unsigned contradiction=0;contradiction<5;++contradiction){
            OwnerWitness owner;owner.live=false;
            NetworkOwnerEventResult event{};event.network.state=NetworkLoopState::clock_failed;
            switch(contradiction){
            case 0:owner.live=true;break;
            case 1:owner.stopped=false;break;
            case 2:event.network.turn.emplace();break;
            case 3:event.stop=thm::LocalStopStatus::delivered_mock;break;
            case 4:event.display.emplace();break;
            }
            auto sink=[&](char const*) noexcept {++owner.reports;return true;};
            check(selected_runtime_handle_event(owner,event,sink)==D::refused&&
                  owner.closes==1&&!owner.reports&&!owner.live&&owner.stopped,
                  "contradictory clock fault receipt must refuse and retire");
        }
        OwnerWitness live;
        auto report=[&](char const*) noexcept {++live.reports;return false;};
        check(selected_runtime_handle_event(live,no_display,report)==D::keep_running&&
              !live.closes&&!live.reports,"quiet owner event remains live without publication");
        check(selected_runtime_handle_event(live,valid,report)==D::refused&&
              live.closes==1&&live.reports==1&&!live.live,"failed presentation retires the actual owner decision");
        OwnerWitness contradictory;
        NetworkOwnerEventResult false_loss{};false_loss.network.state=NetworkLoopState::input_lost;
        auto no_report=[&](char const*) noexcept {++contradictory.reports;return true;};
        check(selected_runtime_handle_event(contradictory,false_loss,no_report)==D::refused&&
              contradictory.closes==1&&!contradictory.reports,"terminal receipt cannot claim a still-live owner retired");

    }
    {
        // The selected root uses actual unavailable board/HAL implementations,
        // not fabricated zero readings or synthetic resource admission.
        SelectedRuntimeRoot provider_root;
        check(provider_root.providers_unavailable(),"selected root actual board and HAL unavailable");
        check(provider_root.local_stop()==thm::LocalStopStatus::delivered_mock&&
              provider_root.inhibited()&&provider_root.providers_unavailable(),
              "logical STOP does not create any provider capability");
        NetworkOwnerLoop provider_loop(provider_root,1000,5000);
        check(capture_status_api(provider_root,provider_loop,true,thm::WebMethod::get).status()==403,
              "uninitialized owner cannot admit a status read");
        check(provider_loop.dispatch().state==NetworkLoopState::serviced,
              "live selected owner produces initial turn");
        const bool provider_status_staged=provider_loop.stage_local_read(provider_root,1);
        (void)provider_loop.dispatch_notifications(owner_status_read_bit);
        const auto never_observed=capture_status_api(provider_root,provider_loop,true,thm::WebMethod::get,1);
        check(provider_status_staged&&never_observed.status()==200&&never_observed.projection()==SelectedStatus::unavailable&&
              never_observed.body().find("\"thermal\":\"unavailable\"")!=std::string_view::npos&&
              never_observed.body().find("\"preview\":\"unavailable\"")!=std::string_view::npos&&
              selected_status_report(never_observed.projection())==selected_runtime_unavailable_report,
              "unevaluated STOP is unavailable, not stale or observed");
        const auto stale=provider_loop.dispatch_notifications(owner_display_bit);
        unsigned reports=0,posts=0,turns=0;
        auto sink=[&](char const*) noexcept {++reports;return true;};
        check(stale.display&&provider_root.owner_available()&&
              selected_runtime_present(provider_root,stale,[&](char const* token) noexcept {
                  ++reports;return token==selected_runtime_unavailable_report;
              })==SelectedPresentationStatus::presented&&reports==1,
              "unevaluated selected owner publishes unavailable evidence, never a preview grant");
        (void)provider_loop.dispatch_notifications(0);
        provider_root.close();
        check(capture_status_api(provider_root,provider_loop,true,thm::WebMethod::get).status()==403,
              "retirement vetoes even an unconsumed quiet read");
        check(provider_root.providers_unavailable()&&provider_root.inhibited()&&!provider_root.owner_available(),
              "retirement never grants provider capability or live owner");
        check(selected_runtime_present(provider_root,stale,sink)==SelectedPresentationStatus::invalid_event&&reports==1,
              "previously valid display event cannot publish after actual root retirement");
        const auto boot=selected_runtime_boot(provider_root,[&](std::uint32_t) noexcept {++posts;return true;},
            [&]() noexcept {++turns;return stale;},sink);
        check(boot==SelectedBootStatus::stop_not_observed&&!posts&&!turns&&reports==1,
              "closed selected owner cannot restart or post startup work");
    }
    {
        // Exact synchronous borrowed delivery; no response can escape
        // the production API by value and the owner refuses callback reentry.
        static_assert(!std::is_copy_constructible_v<SelectedStatusResponse>);
        static_assert(!std::is_move_constructible_v<SelectedStatusResponse>);
        SelectedRuntimeRoot root;
        NetworkOwnerLoop loop(root,1000,5000);
        (void)loop.local_stop();(void)loop.dispatch();
        struct SinkContext {
            SelectedRuntimeRoot& root;
            NetworkOwnerLoop<SelectedRuntimeRoot>& loop;
            unsigned calls{};
            bool reentry_refused{};
        } context{root,loop};
        const SelectedStatusSink sink{&context,[](void* p,SelectedStatusResponse const& response) noexcept {
            auto& c=*static_cast<SinkContext*>(p);++c.calls;
            c.reentry_refused=c.loop.dispatch_notifications(0).network.state==NetworkLoopState::invalid&&
                c.loop.local_stop()==thm::LocalStopStatus::unavailable&&
                !c.loop.stage_local_read(c.root,2)&&
                capture_status_api(c.root,c.loop,true,thm::WebMethod::get,1).calls==0;
            return response.status()==200&&!response.body().empty();
        }};
        check(loop.stage_local_read(root,1),"stage exact local sink");
        (void)loop.dispatch_notifications(owner_status_read_bit);
        check(root.local_status_api(loop,true,thm::WebMethod::get,1,sink)==SelectedStatusDelivery::delivered&&
              context.calls==1&&context.reentry_refused&&root.owner_available(),
              "same-turn sink under owner reentry guard");
        check(root.local_status_api(loop,true,thm::WebMethod::get,1,sink)==SelectedStatusDelivery::refused&&
              context.calls==1,"delivery receipt cannot replay sink");
        check(loop.stage_local_read(root,2),"stage rejected approval");
        (void)loop.dispatch_notifications(owner_status_read_bit);
        check(root.local_status_api(loop,false,thm::WebMethod::get,2,sink)==SelectedStatusDelivery::refused&&
              context.calls==1,"denied approval never calls sink");
        check(loop.stage_local_read(root,3),"stage failing sink");
        (void)loop.dispatch_notifications(owner_status_read_bit);
        const SelectedStatusSink failure{&context,[](void* p,SelectedStatusResponse const&) noexcept {
            ++static_cast<SinkContext*>(p)->calls;return false;
        }};
        check(root.local_status_api(loop,true,thm::WebMethod::get,3,failure)==SelectedStatusDelivery::sink_failed&&
              context.calls==2&&!root.owner_available()&&root.inhibited(),
              "failed borrowed sink retires root without retry");
        check(root.local_status_api(loop,true,thm::WebMethod::get,3,sink)==SelectedStatusDelivery::refused&&
              context.calls==2,"retired sink cannot publish stale response");
    }
    {
        // Pending status work must be destroyed at every priority and
        // terminal boundary, never carried into a later quiet turn.
        for(const auto bit:{owner_stop_bit,owner_display_bit,owner_input_loss_bit,16U}){
            SelectedRuntimeRoot root;
            NetworkOwnerLoop loop(root,1000,5000);
            (void)loop.local_stop();(void)loop.dispatch();
            check(loop.stage_local_read(root,1),"stage exact status identity before priority");
            const auto priority=loop.dispatch_notifications(bit|owner_status_read_bit);
            (void)loop.dispatch_notifications(0);
            (void)loop.dispatch_notifications(owner_status_read_bit);
            check(capture_status_api(root,loop,true,thm::WebMethod::get,1).status()==403&&
                  !loop.stage_local_read(root,1),
                  "priority/terminal notification destroys pending status and rejects replay");
            if(bit==owner_stop_bit)check(priority.stop.has_value(),"STOP outranks status");
            if(bit==owner_display_bit)check(priority.display.has_value(),"display outranks status");
            if(bit==owner_input_loss_bit)check(priority.network.state==NetworkLoopState::input_lost,"loss outranks status");
            if(bit==16U)check(priority.network.state==NetworkLoopState::notification_invalid,"invalid bits outrank status");
        }
    }
    {
        // Trusted, sequenced presentation producer; no real GPIO or task.
        using S=SelectedInputStatus;
        SelectedLocalInputStream stream(7);
        unsigned posts=0;
        std::uint32_t bits=0;
        auto post=[&](std::uint32_t value) noexcept {++posts;bits|=value;return true;};
        check(stream.presentation(8,1,post)==S::invalid&&
              stream.presentation(7,0,post)==S::invalid&&posts==0,
              "foreign session or zero sequence posts nothing");
        SelectedLocalInputStream unbound(0);
        check(unbound.presentation(0,1,post)==S::invalid&&posts==0,
              "unbound input cannot present");
        check(stream.presentation(7,1,post)==S::posted&&bits==owner_display_bit&&posts==1,
              "first exact sequence posts presentation only");
        check(stream.presentation(7,1,post)==S::replay&&posts==1,
              "replayed presentation cannot post");
        check(stream.presentation(7,2,post)==S::posted&&posts==2&&bits==owner_display_bit,
              "contiguous requests may coalesce without losing sequence validation");
        check(stream.presentation(7,4,post)==S::loss_posted&&posts==3&&
              bits==(owner_display_bit|owner_input_loss_bit),
              "sequence gap posts distinct terminal input loss");
        check(stream.presentation(7,3,post)==S::loss_posted&&
              stream.notify_loss(post)==S::loss_posted&&posts==3,
              "lost stream cannot resume or repost loss");
        check(stream.stop(post)&&posts==4&&(bits&owner_stop_bit),
              "dedicated STOP remains independent of lost stream metadata");
        SelectedRuntimeRoot selected;
        NetworkOwnerLoop loop(selected,1000,5000);
        check(loop.dispatch().state==NetworkLoopState::serviced,"selected input owner initialized");
        const auto lost=loop.dispatch_notifications(bits|owner_work_bit);
        check(lost.network.state==NetworkLoopState::input_lost&&!lost.network.turn&&
              !lost.network.wake&&!lost.stop&&!lost.display&&!selected_runtime_event_ok(lost)&&
              selected.inhibited()&&selected.poll_network_turn().wifi==WifiConnectionState::closed,
              "coalesced loss dominates STOP, work and display and closes actual root");
        check(loop.dispatch_notifications(owner_stop_bit|owner_display_bit).network.state==NetworkLoopState::input_lost&&
              loop.dispatch(true).state==NetworkLoopState::input_lost&&
              loop.wait_clock_failed().state==NetworkLoopState::input_lost&&
              !loop.observe_wait_clock(0)&&loop.local_stop()==thm::LocalStopStatus::unavailable,
              "terminal loss prevents later provider work or false STOP receipt");
        // Failure to queue a notification never counts as delivery.
        for(bool loss_post_ok:{false,true}){
            SelectedLocalInputStream failed(7);
            unsigned attempts=0;
            auto fail_post=[&](std::uint32_t value) noexcept {
                ++attempts;return value==owner_input_loss_bit&&loss_post_ok;
            };
            const auto expected=loss_post_ok?S::loss_posted:S::loss_post_failed;
            check(failed.presentation(7,1,fail_post)==expected&&attempts==2&&
                  failed.presentation(7,2,fail_post)==expected&&
                  failed.notify_loss(fail_post)==expected&&attempts==2,
                  "presentation post failure escalates once; loss delivery failure remains explicit");
        }
        {
            SelectedLocalInputStream mixed(21);
            unsigned reads=0,losses=0;
            auto mixed_post=[&](std::uint32_t bit) noexcept {
                if(bit==owner_input_loss_bit)++losses;
                return true;
            };
            auto read=[&](std::uint64_t id) noexcept {++reads;return id==2;};
            check(mixed.presentation(21,1,mixed_post)==S::posted&&
                  mixed.status(22,2,mixed_post,read)==S::invalid&&reads==0&&
                  mixed.status(21,1,mixed_post,read)==S::replay&&reads==0,
                  "status shares presentation session and replay boundary");
            check(mixed.status(21,2,mixed_post,read)==S::posted&&reads==1&&
                  mixed.presentation(21,2,mixed_post)==S::replay&&
                  mixed.presentation(21,3,mixed_post)==S::posted,
                  "mixed status and presentation advance one contiguous sequence");
            check(mixed.status(21,5,mixed_post,read)==S::loss_posted&&reads==1&&losses==1&&
                  mixed.status(21,4,mixed_post,read)==S::loss_posted&&reads==1&&losses==1,
                  "status gap latches loss without staging a read");
            for(bool loss_ok:{false,true}){
                SelectedLocalInputStream failed(21);
                unsigned attempts=0;
                auto loss=[&](std::uint32_t bit) noexcept {++attempts;return bit==owner_input_loss_bit&&loss_ok;};
                auto reject=[](std::uint64_t) noexcept {return false;};
                const auto expected=loss_ok?S::loss_posted:S::loss_post_failed;
                check(failed.status(21,1,loss,reject)==expected&&
                      failed.presentation(21,2,loss)==expected&&attempts==1,
                      "failed status post latches loss for both request types");
            }
        }
        SelectedLocalInputStream explicit_loss(0);
        bits=0;posts=0;
        check(explicit_loss.notify_loss(post)==S::loss_posted&&bits==owner_input_loss_bit&&posts==1,
              "explicit loss bypasses invalid stream metadata");
        // Observe exact close calls without adding a physical provider.
        struct LossRoot {
            unsigned polls{},stops{},displays{},closes{};
            CandidateNetworkTurn poll_network_turn() noexcept {++polls;return {};}
            thm::LocalStopStatus local_stop() noexcept {++stops;return thm::LocalStopStatus::delivered_mock;}
            CandidateLocalDisplay local_dashboard() noexcept {++displays;return {};}
            void close() noexcept {++closes;}
        } witness;
        // Reused output must never expose the earlier wake/STOP/display/
        // claim; exercise actual dispatch (including terminal priority)
        // with all mutually exclusive slots intentionally poisoned.
        const auto poison=[](NetworkOwnerEventResult& result) noexcept {
            result.network.state=NetworkLoopState::serviced;
            result.network.turn.emplace();result.network.wake=123;
            result.stop=thm::LocalStopStatus::delivered_mock;result.display.emplace();
        };
        const auto empty=[](NetworkOwnerEventResult const& result) noexcept {
            return !result.network.turn&&!result.network.wake&&!result.stop&&!result.display;
        };
        LossRoot reused_root;
        NetworkOwnerLoop reused(reused_root,1000,5000);
        NetworkOwnerEventResult result{};
        poison(result);reused.dispatch_notifications_into(owner_stop_bit|owner_display_bit|owner_work_bit,result);
        check(result.network.state==NetworkLoopState::invalid&&result.stop==thm::LocalStopStatus::delivered_mock&&
              !result.network.turn&&!result.network.wake&&!result.display&&reused_root.stops==1&&
              !reused_root.polls&&!reused_root.displays,"owned output removes stale claims before STOP");
        poison(result);reused.dispatch_notifications_into(0,result);
        check(result.network.state==NetworkLoopState::serviced&&result.network.turn&&
              !result.stop&&!result.display&&reused_root.polls==1,"owned output clears prior STOP and display on work");
        poison(result);reused.dispatch_notifications_into(owner_display_bit,result);
        check(result.network.state==NetworkLoopState::waiting&&result.display&&
              !result.stop&&!result.network.turn&&reused_root.displays==1,
              "owned output keeps explicit display separate from network result");
        poison(result);reused.dispatch_notifications_into(16U|owner_stop_bit,result);
        check(result.network.state==NetworkLoopState::notification_invalid&&empty(result)&&reused_root.closes==1&&
              reused_root.stops==1,"owned output rejects malformed notifications without retaining claims");
        poison(result);reused.dispatch_notifications_into(owner_stop_bit|owner_display_bit,result);
        check(result.network.state==NetworkLoopState::notification_invalid&&empty(result)&&reused_root.closes==1,
              "terminal invalid dispatch clears all reused output");
        LossRoot loss_root;
        NetworkOwnerLoop loss_loop(loss_root,2,1);
        poison(result);loss_loop.dispatch_notifications_into(owner_input_loss_bit|owner_stop_bit|16U,result);
        check(result.network.state==NetworkLoopState::input_lost&&empty(result)&&loss_root.closes==1&&
              !loss_root.stops&&!loss_root.polls,"owned output preserves input-loss priority");
        LossRoot cadence_root;
        NetworkOwnerLoop cadence_loop(cadence_root,2,1);
        poison(result);cadence_loop.dispatch_notifications_into(0,result);
        check(result.network.state==NetworkLoopState::invalid&&empty(result)&&!cadence_root.polls,
              "invalid cadence returns no stale event");
        LossRoot clock_root;
        NetworkOwnerLoop clock_result_loop(clock_root,1,2);
        result={};
        result.network.turn.emplace();result.network.wake=123;
        clock_result_loop.wait_clock_failed_into(result.network);
        check(result.network.state==NetworkLoopState::clock_failed&&empty(result)&&
              clock_root.closes==1,"owned wait clock failure removes stale wake and network claim");
        poison(result);clock_result_loop.dispatch_notifications_into(owner_stop_bit,result);
        check(result.network.state==NetworkLoopState::clock_failed&&empty(result)&&
              clock_root.closes==1&&!clock_root.stops,"owned output preserves clock-failure retirement");
        NetworkOwnerLoop invalid(witness,2,1);
        const auto first=invalid.dispatch_notifications(owner_input_loss_bit|owner_stop_bit|owner_work_bit|owner_display_bit);
        const auto again=invalid.dispatch_notifications(owner_input_loss_bit);
        check(first.network.state==NetworkLoopState::input_lost&&
              again.network.state==NetworkLoopState::input_lost&&witness.closes==1&&
              !witness.polls&&!witness.stops&&!witness.displays,
              "loss bypasses invalid cadence and closes exactly once before any work");
        LossRoot clock_witness;
        NetworkOwnerLoop clock_loop(clock_witness,1,2);
        check(clock_loop.wait_clock_failed().state==NetworkLoopState::clock_failed&&clock_witness.closes==1&&
              clock_loop.dispatch_notifications(owner_input_loss_bit).network.state==NetworkLoopState::input_lost&&
              clock_witness.closes==1&&!clock_witness.polls&&!clock_witness.stops&&!clock_witness.displays,
              "input loss after clock failure does not repeat root cleanup");
        // Unknown bits on the reserved notification slot are terminal,
        // even when coalesced with recognized work or STOP. Test both a
        // low unused bit and the highest bit; zero is a normal timeout.
        for(std::uint32_t unexpected:{16U,0x80000000U}){
            for(std::uint32_t known:{0U,owner_work_bit,owner_stop_bit,
                owner_display_bit,owner_work_bit|owner_stop_bit|owner_display_bit,
                owner_input_loss_bit|owner_stop_bit|owner_work_bit|owner_display_bit}){
                LossRoot malformed;
                NetworkOwnerLoop invalid_bits(malformed,2,1);
                const auto event=invalid_bits.dispatch_notifications(unexpected|known);
                const auto expected=(known&owner_input_loss_bit)?
                    NetworkLoopState::input_lost:NetworkLoopState::notification_invalid;
                check(event.network.state==expected&&!event.network.turn&&!event.network.wake&&
                      !event.stop&&!event.display&&malformed.closes==1&&
                      !malformed.polls&&!malformed.stops&&!malformed.displays,
                      "invalid reserved notification refuses coalesced work and closes once");
                check(invalid_bits.dispatch_notifications(owner_stop_bit|owner_display_bit).network.state==expected&&
                      invalid_bits.dispatch(true).state==expected&&
                      invalid_bits.wait_clock_failed().state==expected&&!invalid_bits.observe_wait_clock(0)&&
                      invalid_bits.local_stop()==thm::LocalStopStatus::unavailable&&malformed.closes==1,
                      "invalid reserved notification is terminal across all owner entry points");
            }
        }
        check(clock_loop.dispatch_notifications(16U).network.state==NetworkLoopState::input_lost&&
              clock_witness.closes==1,"malformed notification cannot change prior terminal loss");
        LossRoot clock_first;
        NetworkOwnerLoop faulted(clock_first,1,2);
        check(faulted.wait_clock_failed().state==NetworkLoopState::clock_failed&&
              faulted.dispatch_notifications(16U|owner_stop_bit).network.state==NetworkLoopState::clock_failed&&
              clock_first.closes==1&&!clock_first.stops&&!clock_first.polls&&!clock_first.displays,
              "malformed notification after clock fault does not repeat cleanup");
        // A closed clock-faulted root must not receive later STOP or work.
        // Test both valid and invalid cadence; the latched fault dominates
        // configuration checks, while explicit loss keeps its priority.
        for(const auto cadence:{1U,3U}){
            LossRoot after_fault;
            NetworkOwnerLoop terminal(after_fault,cadence,2);
            check(terminal.wait_clock_failed().state==NetworkLoopState::clock_failed&&
                  terminal.local_stop()==thm::LocalStopStatus::unavailable&&
                  terminal.dispatch(true).state==NetworkLoopState::clock_failed&&
                  terminal.wait_clock_failed().state==NetworkLoopState::clock_failed&&
                  !terminal.observe_wait_clock(0),
                  "clock failure remains terminal across direct entry points");
            for(std::uint32_t bits:{0U,owner_stop_bit,owner_display_bit,owner_work_bit,
                owner_stop_bit|owner_display_bit|owner_work_bit,16U|owner_stop_bit}){
                const auto event=terminal.dispatch_notifications(bits);
                check(event.network.state==NetworkLoopState::clock_failed&&
                      !event.network.turn&&!event.network.wake&&!event.stop&&!event.display&&
                      after_fault.closes==1&&!after_fault.stops&&!after_fault.polls&&!after_fault.displays,
                      "clock failure refuses later notifications without another root call");
            }
            check(terminal.dispatch_notifications(owner_input_loss_bit|owner_stop_bit).network.state==
                  NetworkLoopState::input_lost&&after_fault.closes==1&&!after_fault.stops,
                  "explicit input loss after clock failure preserves one close");
        }
        // A display can observe retirement during a waiting turn. Its
        // receipt must discard the prior wake and force a fresh dispatch,
        // never combine a network claim with the display observation.
        struct RetiringDisplayRoot {
            unsigned polls{},displays{},stops{},closes{};
            bool retired{};
            std::optional<NetworkTick> expires{};
            CandidateNetworkTurn poll_network_turn() noexcept {
                ++polls;CandidateNetworkTurn turn{};
                turn.wifi=retired?WifiConnectionState::retired:WifiConnectionState::admitted;
                if(!retired)turn.cleanup_deadline=expires;
                return turn;
            }
            thm::LocalStopStatus local_stop() noexcept {++stops;return thm::LocalStopStatus::delivered_mock;}
            CandidateLocalDisplay local_dashboard() noexcept {
                ++displays;retired=true;CandidateLocalDisplay display{};
                const auto now=platform_monotonic_tick();
                if(now&&expires&&*now<*expires)
                    std::this_thread::sleep_for(std::chrono::microseconds(*expires-*now+1000));
                display.wifi=WifiConnectionState::retired;return display;
            }
            void close() noexcept {++closes;}
        } retiring;
        NetworkOwnerLoop retiring_loop(retiring,1000000000,2000000000);
        const auto pending=retiring_loop.dispatch_notifications(owner_work_bit|owner_display_bit);
        check(pending.network.state==NetworkLoopState::serviced&&pending.network.turn&&
              pending.network.wake&&!pending.display&&!pending.stop&&
              retiring.polls==1&&!retiring.displays,
              "coalesced work defers presentation without losing it");
        const auto retired_display=retiring_loop.dispatch_notifications(0);
        check(retired_display.network.state==NetworkLoopState::waiting&&!retired_display.network.turn&&
              !retired_display.network.wake&&!retired_display.stop&&retired_display.display&&
              retired_display.display->wifi==WifiConnectionState::retired&&
              retiring.polls==1&&retiring.displays==1,
              "retiring display discards the previously scheduled wake");
        const auto retired_turn=retiring_loop.dispatch_notifications(0);
        const auto retired_idle=retiring_loop.dispatch_notifications(0);
        check(retired_turn.network.state==NetworkLoopState::serviced&&retired_turn.network.turn&&
              retired_turn.network.turn->wifi==WifiConnectionState::retired&&!retired_turn.network.wake&&
              !retired_turn.display&&!retired_turn.stop&&retired_idle.network.state==NetworkLoopState::waiting&&
              !retired_idle.network.turn&&!retired_idle.network.wake&&!retired_idle.display&&!retired_idle.stop&&
              retiring.polls==2&&retiring.displays==1&&!retiring.stops&&!retiring.closes,
              "retirement forces one fresh turn and leaves no stale display or wake");
        // A late retiring dashboard must also keep an immediately due
        // wake until the next dispatch. Clearing it while suppressing the
        // display would allow the SDK adapter to wait indefinitely.
        RetiringDisplayRoot late_retiring;
        late_retiring.expires=platform_deadline(platform_monotonic_tick(),750000);
        NetworkOwnerLoop late_retiring_loop(late_retiring,1000000000,2000000000);
        const auto before_late=late_retiring_loop.dispatch_notifications(owner_work_bit|owner_display_bit);
        const auto late_display=late_retiring_loop.dispatch_notifications(0);
        check(late_retiring.expires&&before_late.network.state==NetworkLoopState::serviced&&
              before_late.network.wake==late_retiring.expires&&late_retiring.retired&&late_retiring.displays==1&&
              late_display.network.state==NetworkLoopState::waiting&&late_display.network.wake==late_retiring.expires&&
              !late_display.network.turn&&!late_display.stop&&!late_display.display&&late_retiring.polls==1,
              "late retiring dashboard suppressed without dropping due wake");
        const auto late_retired_turn=late_retiring_loop.dispatch_notifications(0);
        const auto late_retired_idle=late_retiring_loop.dispatch_notifications(0);
        check(late_retired_turn.network.state==NetworkLoopState::serviced&&late_retired_turn.network.turn&&
              late_retired_turn.network.turn->wifi==WifiConnectionState::retired&&!late_retired_turn.network.wake&&
              !late_retired_turn.display&&!late_retired_turn.stop&&late_retired_idle.network.state==NetworkLoopState::waiting&&
              !late_retired_idle.network.turn&&!late_retired_idle.network.wake&&!late_retired_idle.display&&
              late_retiring.polls==2&&late_retiring.displays==1&&!late_retiring.stops&&!late_retiring.closes,
              "late retiring dashboard forces fresh turn without further presentation or repeated cleanup");
        // A live turn without a representable next wake is terminal.
        // In particular, a provisional network result must not escape
        // the named result on this failure path.
        RetiringDisplayRoot overflow;
        constexpr auto max_interval=std::numeric_limits<NetworkTick>::max();
        NetworkOwnerLoop overflow_loop(overflow,max_interval,max_interval);
        const auto overflow_event=overflow_loop.dispatch_notifications(owner_work_bit|owner_display_bit);
        const auto overflow_again=overflow_loop.dispatch_notifications(owner_display_bit);
        check(overflow_event.network.state==NetworkLoopState::clock_failed&&
              !overflow_event.network.turn&&!overflow_event.network.wake&&!overflow_event.stop&&!overflow_event.display&&
              overflow_again.network.state==NetworkLoopState::clock_failed&&
              !overflow_again.network.turn&&!overflow_again.network.wake&&!overflow_again.stop&&!overflow_again.display&&
              overflow.polls==1&&overflow.closes==1&&!overflow.displays&&!overflow.stops,
              "unrepresentable live wake erases provisional turn and pending display before terminal cleanup");
    }
    {
        static_assert(owner_finite_tick_cap(0)==0);
        static_assert(owner_finite_tick_cap(1)==0);
        static_assert(owner_finite_tick_cap(UINT16_MAX)==UINT16_MAX-1U);
        static_assert(owner_finite_tick_cap(UINT32_MAX)==UINT32_MAX-1U);
        static_assert(owner_finite_tick_cap(std::uint64_t{UINT32_MAX}+1U)==UINT32_MAX);
        static_assert(owner_finite_tick_cap(UINT64_MAX)==UINT32_MAX);
        check(owner_wait_ticks(0,UINT64_MAX,1000,owner_finite_tick_cap(UINT64_MAX))==UINT32_MAX&&
              owner_wait_ticks(0,UINT64_MAX,1000,owner_finite_tick_cap(UINT32_MAX))==UINT32_MAX-1U,
              "finite wait saturates without using the actual SDK indefinite sentinel");
        check(owner_wait_ticks(10,10,100,65534)==0&&owner_wait_ticks(10,9,100,65534)==0&&
              owner_wait_ticks(0,1,100,65534)==1&&owner_wait_ticks(0,10000,100,65534)==1&&
              owner_wait_ticks(0,10001,100,65534)==2&&
              owner_wait_ticks(0,std::numeric_limits<NetworkTick>::max(),100,65534)==65534&&
              owner_wait_ticks(0,1000000,1000,3)==3&&
              owner_wait_ticks(0,1000000,0,65534)==0&&owner_wait_ticks(0,1000000,100,0)==0,
              "finite notification wait rounds up, saturates and never overflows");
        CandidateNetworkTurn hint{};
        check(!hint.next_wake(100,10,100),"unavailable network has no wake hint");
        hint.wifi=WifiConnectionState::admitted;
        check(hint.next_wake(100,10,100)==200&&
              !hint.next_wake({},10,100)&&!hint.next_wake(100,0,100)&&
              !hint.next_wake(100,101,100)&&
              !hint.next_wake(std::numeric_limits<NetworkTick>::max()-5,10,100),
              "idle cadence and invalid or overflowing hint refusal");
        hint.service_active=true;
        check(hint.next_wake(100,10,100)==110,"active signed cadence");
        hint.cleanup_deadline=105;
        check(hint.next_wake(100,10,100)==105&&hint.next_wake(106,10,100)==106,
              "earlier or overdue cleanup bounds active cadence");
        hint.cleanup_deadline=std::numeric_limits<NetworkTick>::max()-2;
        check(hint.next_wake(std::numeric_limits<NetworkTick>::max()-5,10,100)==hint.cleanup_deadline,
              "finite known cleanup survives cadence overflow");
        hint.cleanup_deadline.reset();
        hint.wifi=WifiConnectionState::testing;
        check(hint.next_wake(100,10,100)==200,"setup monitoring cadence cannot be accelerated by stale progress");
        hint={};hint.wifi=WifiConnectionState::unconfigured;
        check(!hint.requires_wake()&&!hint.next_wake(100,10,100),
              "empty unconfigured root never wakes periodically");
        hint.service_running=true;
        check(hint.requires_wake()&&hint.next_wake(100,10,100)==200,
              "unconfigured owned idle service uses monitor cadence");
        hint.service_running=false;hint.printer_http=PrinterHttpProgress::pending;hint.cleanup_deadline=105;
        check(hint.requires_wake()&&hint.next_wake(100,10,100)==105&&hint.next_wake(106,10,100)==106,
              "unconfigured owned printer clamps to its exact deadline");
        hint.wifi=WifiConnectionState::retired;
        check(!hint.requires_wake()&&!hint.next_wake(100,10,100),
              "retired Wi-Fi cannot revive a stale owned transport hint");
    }
    {
        Fixture f;auto ports=f.ports();
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},ports);
        NetworkOwnerLoop idle_loop(app,1000000,2000000);
        NetworkOwnerLoop invalid_loop(app,2,1);
        check(invalid_loop.dispatch().state==NetworkLoopState::invalid&&f.network_reads==0&&
              invalid_loop.dispatch_notifications(owner_stop_bit).stop==thm::LocalStopStatus::delivered_mock&&f.network_reads==0,
              "invalid cadence cannot drive root but cannot block local STOP");
        const auto first=idle_loop.dispatch();
        const auto quiet=idle_loop.dispatch();
        check(first.state==NetworkLoopState::serviced&&first.turn&&
              first.turn->wifi==WifiConnectionState::idle&&!first.wake&&
              quiet.state==NetworkLoopState::waiting&&!quiet.turn&&!quiet.wake&&f.network_reads==0,
              "idle root sleeps until explicit work without provider reads");
        const auto presentation=idle_loop.dispatch_notifications(owner_display_bit);
        check(presentation.display&&!presentation.display->enabled&&!presentation.network.turn&&
              !presentation.network.wake&&f.network_reads==0,
              "idle display is explicit, disabled and does not sample network");
        Fixture alternate_initial;
        check(!app.select_printer(ports.network,config)&&
              !app.select_printer(alternate_initial.ports().network,config)&&
              app.wifi_setup_state()==R::refused&&f.starts==0,
              "configured setup must not admit network before confirmed trial");
        check(app.begin_wifi_setup(1,1,20,5000000,false)==R::refused&&f.starts==0&&
              app.begin_wifi_setup(1,1,20,5000000,true)==R::testing&&f.starts==1&&
              f.record==WifiProfileRecord{1,10},"explicit local setup retains old profile");
        const auto scheduled=idle_loop.dispatch(true);
        const auto early=idle_loop.dispatch();
        check(scheduled.state==NetworkLoopState::serviced&&scheduled.turn&&
              scheduled.turn->wifi==WifiConnectionState::testing&&scheduled.wake&&
              early.state==NetworkLoopState::waiting&&!early.turn&&early.wake==scheduled.wake,
              "explicit work wakes setup loop; early dispatch is suppressed");
        check(!app.select_printer(ports.network,config)&&
              app.confirm_wifi_setup(2,true)==R::refused&&app.cancel_wifi_setup(2)==R::refused&&
              app.poll_wifi_setup()==R::testing&&f.aborts==0,"trial excludes network use; foreign calls do not clear transaction");
        check(app.confirm_wifi_setup(1,true)==R::refused&&f.commits==0&&
              app.local_stop()==thm::LocalStopStatus::delivered_mock&&f.aborts==0&&
              app.wifi_setup_state()==R::testing,"no fresh trial, STOP independent of setup provider");
        f.trial_ready=true;f.allow=false;
        check(app.confirm_wifi_setup(1,false)==R::refused&&app.confirm_wifi_setup(1,true)==R::refused&&
              f.commits==0&&app.wifi_setup_state()==R::testing,"commit requires both local and borrowed approval");
        f.allow=true;
        Fixture alternate;
        const auto alternate_port=alternate.ports().network;
        check(app.confirm_wifi_setup(1,true)==R::committed&&f.record==WifiProfileRecord{2,20}&&
              f.commits==1&&!app.select_printer(alternate_port,config)&&app.select_printer(ports.network,config)&&
              app.begin_wifi_setup(2,2,30,5000000,true)==R::refused&&f.starts==1&&
              !app.thermal().heater.applied()&&!app.thermal().fan.applied(),
              "confirmed setup opens network boundary only; no reconfiguration after admission");
        const auto live=idle_loop.dispatch(true);
        const auto reads=f.network_reads;
        const auto skipped=idle_loop.dispatch();
        check(live.state==NetworkLoopState::serviced&&live.turn&&live.turn->wifi==WifiConnectionState::admitted&&
              live.wake&&skipped.state==NetworkLoopState::waiting&&!skipped.turn&&f.network_reads==reads,
              "early admitted dispatch avoids network reads");
        f.network_missing=true;
        const auto lost=idle_loop.dispatch(true);
        check(lost.turn&&lost.turn->wifi==WifiConnectionState::retired&&!lost.wake&&
              idle_loop.dispatch().state==NetworkLoopState::waiting,
              "explicit loss event bypasses timer and retires polling");
        check(!idle_loop.observe_wait_clock(0)&&
              app.wifi_connection_state()==WifiConnectionState::closed&&
              idle_loop.dispatch_notifications(owner_display_bit).network.state==NetworkLoopState::clock_failed,
              "backward wait clock closes the root and refuses presentation");
    }
    for(bool expired:{false,true}){
        Fixture f;auto ports=f.ports();
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},ports);
        check(app.begin_wifi_setup(1,1,20,expired?100000:5000000,true)==R::testing,
              "cooperative setup turn fixture");
        f.trial_ready=true;
        const auto reads=f.network_reads;
        const auto healthy=app.poll_network_turn();
        check(healthy.wifi==WifiConnectionState::testing&&!healthy.signed_exchange&&
              !healthy.printer_http&&!healthy.service_running&&f.commits==0&&
              f.aborts==0&&f.network_reads==reads&&healthy.next_wake(100,10,100)==200&&
              f.staged&&healthy.cleanup_deadline==f.staged->expiry&&
              healthy.next_wake(f.staged->expiry-1,10,100)==f.staged->expiry,
              "setup turn monitors original deadline without confirming or driving consumers");
        if(expired){
            // Wait only in the host fixture, not the owner turn. Expiry
            // is a real platform monotonic deadline rather than a fake receipt.
            usleep(120000);
        }else f.record={2,30}; // external durable selection drift
        const auto ended=app.poll_network_turn();
        const auto expected=expired?WifiConnectionState::canceled:WifiConnectionState::uncertain;
        check(ended.wifi==expected&&!ended.signed_exchange&&!ended.printer_http&&
              !ended.service_running&&f.starts==1&&f.aborts==1&&f.commits==0&&!f.staged&&
              !app.wifi_network_port().context&&app.confirm_wifi_setup(1,true)==R::refused&&
              f.record==(expired?WifiProfileRecord{1,10}:WifiProfileRecord{2,30}),
              "setup turn cleans expired or drifted trial without commit or publication");
        check(app.poll_network_turn().wifi==expected&&f.aborts==1&&!ended.cleanup_deadline&&
              !ended.next_wake(100,10,100),
              "terminal setup turn does not repeat cleanup or schedule a wake");
    }
    // Actual composed application root with an existing synthetic Wi-Fi
    // trial, and a borrowed preference read crossing its cleanup deadline.
    // The callback only reads mock preference state; it cannot commit or
    // consume the trial. Use the actual monotonic epoch, not a fake tick.
    for(unsigned phase=0;phase<3;++phase){
        Fixture f;auto ports=f.ports();
        struct Preference {
            std::optional<NetworkTick> delay_until{},entered{},finished{};
            unsigned reads{},writes{};
        } prefs;
        const CandidateLocalStorage local{{&prefs,[](void* p) noexcept -> thm::ConfigRead {
            auto& x=*static_cast<Preference*>(p);++x.reads;x.entered=platform_monotonic_tick();
            if(x.entered&&x.delay_until&&*x.entered<*x.delay_until)
                std::this_thread::sleep_for(std::chrono::microseconds(*x.delay_until-*x.entered+1000));
            x.finished=platform_monotonic_tick();
            return {thm::ConfigReadStatus::record,thm::MockConfigRecord{thm::mock_config_schema,1,{true,1}}};
        },[](void* p,thm::MockConfigRecord const&,thm::MockConfigRecord const&) noexcept {
            ++static_cast<Preference*>(p)->writes;return thm::ConfigCommit::not_committed;
        }},{},0};
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,local,{},ports);
        check(app.begin_wifi_setup(1,1,20,750000,true)==R::testing&&f.staged,
              "dashboard cleanup deadline trial fixture");
        if(!f.staged)::thm::qualification::test_diagnostic::abort_at();
        const auto expiry=f.staged->expiry;
        NetworkOwnerLoop loop(app,2000000,5000000);
        const auto first=loop.dispatch_notifications(owner_work_bit|owner_display_bit);
        check(first.network.state==NetworkLoopState::serviced&&first.network.turn&&
              first.network.turn->wifi==WifiConnectionState::testing&&first.network.wake==expiry&&
              !first.display&&!first.stop&&!prefs.reads&&!f.aborts,
              "first owner turn defers display to the explicit trial cleanup deadline");
        const auto network_reads=f.network_reads;
        if(phase==1)prefs.delay_until=expiry;
        if(phase==2){
            const auto now=platform_monotonic_tick();
            if(now&&*now<expiry)std::this_thread::sleep_for(std::chrono::microseconds(expiry-*now+1000));
        }
        const auto display=loop.dispatch_notifications(0);
        if(phase==0){
            check(display.network.state==NetworkLoopState::waiting&&!display.network.turn&&
                  display.network.wake==expiry&&!display.stop&&display.display&&display.display->enabled&&
                  display.display->wifi==WifiConnectionState::testing&&prefs.reads==1&&prefs.entered&&
                  prefs.finished&&*prefs.finished<expiry&&!f.aborts&&!prefs.writes,
                  "timely trial dashboard retains exact pending cleanup wake");
            const auto quiet=loop.dispatch_notifications(0);
            check(quiet.network.state==NetworkLoopState::waiting&&quiet.network.wake==expiry&&
                  !quiet.display&&!quiet.network.turn&&prefs.reads==1&&!f.aborts,
                  "timely display consumes its request without additional read");
        }else if(phase==1){
            check(prefs.entered&&prefs.finished&&*prefs.entered<expiry&&*prefs.finished>=expiry&&
                  prefs.reads==1&&!prefs.writes&&!f.aborts,
                  "borrowed preference read started before and returned after exact cleanup deadline");
            check(display.network.state==NetworkLoopState::waiting&&display.network.wake==expiry&&
                  !display.network.turn&&!display.stop&&!display.display,
                  "late dashboard suppressed without consuming next serialized cleanup turn");
            const auto cleanup=loop.dispatch_notifications(0);
            check(cleanup.network.state==NetworkLoopState::serviced&&cleanup.network.turn&&
                  cleanup.network.turn->wifi==WifiConnectionState::canceled&&!cleanup.network.wake&&
                  !cleanup.display&&!cleanup.stop&&f.aborts==1&&!f.staged&&!f.commits&&prefs.reads==1,
                  "due cleanup executes once on next turn without retrying late display");
            const auto quiet=loop.dispatch_notifications(0);
            check(quiet.network.state==NetworkLoopState::waiting&&!quiet.network.turn&&!quiet.network.wake&&
                  !quiet.display&&!quiet.stop&&f.aborts==1&&prefs.reads==1,
                  "late display creates no retry, work or wake after cleanup");
        }else{
            check(display.network.state==NetworkLoopState::serviced&&display.network.turn&&
                  display.network.turn->wifi==WifiConnectionState::canceled&&!display.network.wake&&
                  !display.stop&&!display.display&&!prefs.reads&&f.aborts==1&&!f.staged&&!f.commits,
                  "already due cleanup takes priority without reading pending dashboard");
            const auto fresh=loop.dispatch_notifications(0);
            check(fresh.network.state==NetworkLoopState::waiting&&!fresh.network.turn&&!fresh.network.wake&&
                  !fresh.stop&&fresh.display&&fresh.display->enabled&&fresh.display->wifi==WifiConnectionState::canceled&&
                  prefs.reads==1&&!prefs.writes&&f.aborts==1,
                  "unattempted display serviced only on separate fresh waiting turn");
        }
        check(f.record==WifiProfileRecord{1,10}&&!f.commits&&f.network_reads==network_reads&&!prefs.writes&&
              !app.wifi_network_port().context,
              "dashboard deadline paths preserve prior profile without extra network reads, admission or writes");
    }
    {
        Fixture f;auto ports=f.ports();
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},ports);
        check(app.begin_wifi_setup(1,1,20,5000000,true)==R::testing,"post-commit loss fixture");
        f.trial_ready=true;f.change_on_commit=true;
        check(app.confirm_wifi_setup(1,true)==R::unknown&&f.record==WifiProfileRecord{2,20}&&
              f.commits==1&&f.aborts==0&&!app.select_printer(ports.network,config)&&
              app.begin_wifi_setup(2,2,30,5000000,true)==R::refused&&
              app.local_stop()==thm::LocalStopStatus::delivered_mock,
              "post-commit association loss blocks network despite durable success; STOP independent");
    }
    {
        Fixture f;f.asynchronous_trial=true;auto ports=f.ports();ports.maximum_trial_age=1000000;
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},ports);
        check(app.begin_wifi_setup(1,1,20,5000000,true)==R::testing&&f.staged,"asynchronous trial fixture");
        const auto observed=platform_monotonic_tick();
        if(!observed||!f.staged)::thm::qualification::test_diagnostic::abort_at();
        f.id={2,1};f.evidence=WifiTrialEvidence{*f.staged,f.id,*observed};
        check(app.confirm_wifi_setup(1,true)==R::committed&&f.commits==1&&
              f.evidence->observed_at==*observed&&app.select_printer(ports.network,config),
              "application admits bounded original event without retiming");
    }
    for(bool lost:{false,true}){
        Fixture f;auto ports=f.ports();
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},ports);
        check(app.begin_wifi_setup(1,1,20,5000000,true)==R::testing,"committed identity fixture");
        f.trial_ready=true;
        check(app.confirm_wifi_setup(1,true)==R::committed,"exact trial committed");
        check(app.wifi_connection_state()==WifiConnectionState::admitted,
              "healthy diagnostic observation before first network use");
        if(lost){
            f.network_missing=true;
            check(app.wifi_connection_state()==WifiConnectionState::retired,
                  "pre-use diagnostic observes missing network");
        }else{
            f.id={3,1};
            check(!app.select_printer(ports.network,config),
                  "pre-use printer selection observes replaced link");
        }
        f.id={2,1};f.network_missing=false;
        check(app.begin_wifi_setup(2,2,30,5000000,true)==R::refused&&
              app.wifi_setup_state()==R::committed&&f.starts==1&&f.commits==1&&
              f.aborts==0&&f.record==WifiProfileRecord{2,20},
              "observed loss before first use cannot reopen setup or mutate durable profile");
        check(!app.select_printer(ports.network,config)&&!app.wifi_network_port().context&&
              app.wifi_connection_state()==WifiConnectionState::retired&&
              !app.prepare_network_recovery(false)&&app.prepare_network_recovery(true)&&
              app.wifi_connection_state()==WifiConnectionState::closed,
              "pre-use loss remains sticky and permits explicit retirement only");
    }
    {
        Fixture f;auto ports=f.ports();
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},ports);
        check(app.begin_wifi_setup(1,1,20,5000000,true)==R::testing,
              "healthy pre-use setup fixture");
        f.trial_ready=true;
        check(app.confirm_wifi_setup(1,true)==R::committed&&
              app.wifi_connection_state()==WifiConnectionState::admitted&&
              app.begin_wifi_setup(2,2,30,5000000,true)==R::testing&&
              f.starts==2&&app.cancel_wifi_setup(2)==R::canceled&&
              f.record==WifiProfileRecord{2,20},
              "healthy pre-use observation preserves explicit setup eligibility");
    }
    {
        Fixture f;auto ports=f.ports();
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},ports);
        check(app.wifi_connection_state()==WifiConnectionState::idle&&!app.wifi_network_port().context&&
              app.begin_wifi_setup(1,1,20,5000000,true)==R::testing&&!app.wifi_network_port().context&&
              app.wifi_connection_state()==WifiConnectionState::testing,
              "no raw publication before exact committed trial");
        f.trial_ready=true;
        check(app.confirm_wifi_setup(1,true)==R::committed&&
              app.wifi_connection_state()==WifiConnectionState::admitted,"exported gate fixture");
        const auto gate=app.wifi_network_port();
        const auto now=platform_monotonic_tick();
        check(gate.context&&gate.read&&gate.context!=ports.network.context&&
              addressed_identity(gate.current(now),now)==NetworkIdentity{2,1}&&
              app.begin_wifi_setup(2,2,30,5000000,true)==R::refused&&
              app.select_printer(gate,config),"exported gate is live, accepted by root and consumes setup eligibility");
        f.id={3,1};
        check(app.wifi_connection_state()==WifiConnectionState::retired&&
              app.wifi_setup_state()==R::committed&&!gate.current(platform_monotonic_tick())&&!app.wifi_network_port().context,
              "live diagnostic distinguishes retired link from historical durable commit");
        f.id={2,1};
        check(!gate.current(platform_monotonic_tick())&&!app.wifi_network_port().context,
              "old export cannot regain authority after observed loss");
        app.close();
        check(app.wifi_connection_state()==WifiConnectionState::closed&&
              !gate.current(platform_monotonic_tick())&&!app.wifi_network_port().context,
              "retained export refuses after root close");
    }
    {
        Fixture f;auto ports=f.ports();
        struct Preference {
            thm::MockConfigRecord record{thm::mock_config_schema,1,{true,1}};
            unsigned reads{},writes{};
            bool missing{};
        } prefs;
        const CandidateLocalStorage local{{&prefs,[](void* p) noexcept -> thm::ConfigRead {
            auto& x=*static_cast<Preference*>(p);++x.reads;
            return x.missing?thm::ConfigRead{thm::ConfigReadStatus::absent,{}}:
                thm::ConfigRead{thm::ConfigReadStatus::record,x.record};
        },[](void* p,thm::MockConfigRecord const& before,thm::MockConfigRecord const& after) noexcept {
            auto& x=*static_cast<Preference*>(p);++x.writes;
            if(x.record!=before)return thm::ConfigCommit::not_committed;
            x.record=after;return thm::ConfigCommit::committed;
        }},{},0};
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,local,{},ports);
        auto display=app.local_dashboard();
        check(display.enabled&&display.wifi==WifiConnectionState::idle&&prefs.reads==1&&
              !f.network_reads&&!display.history.heater_applied()&&!display.history.fan_rotation(),
              "local dashboard one preference read, no invented thermal or network state");
        check(app.begin_wifi_setup(1,1,20,5000000,true)==R::testing&&
              app.local_dashboard().wifi==WifiConnectionState::testing,
              "local dashboard shows active trial, not connectivity");
        f.trial_ready=true;
        check(app.confirm_wifi_setup(1,true)==R::committed,"dashboard committed fixture");
        const auto reads=f.network_reads;
        display=app.local_dashboard();
        check(display.enabled&&display.wifi==WifiConnectionState::admitted&&
              f.network_reads==reads+1&&!prefs.writes,
              "live dashboard samples exact committed identity without storage mutation");
        check(!display.printer.provider&&!display.printer.activity&&!display.printer.progress_permille&&
              app.select_printer(ports.network,config)&&app.begin_printer({2,1},1,5000000),
              "dashboard printer absent until explicit session");
        display=app.local_dashboard();
        check(display.printer.provider==pa::PrinterProvider::prusa&&!display.printer.activity&&
              !display.printer.progress_permille,"session without report is not idle or zero");
        auto report=[&](std::uint64_t op,std::string_view body){
            const auto frame=std::string("HTTP/1.1 200 OK\r\nContent-Length: ")+std::to_string(body.size())+
                "\r\nContent-Type: application/json\r\n\r\n"+std::string(body);
            return app.submit_printer({L::http,{2,1},1,op},
                {reinterpret_cast<std::uint8_t const*>(frame.data()),frame.size()},1000000);
        };
        check(report(1,R"({"printer":{"state":"PRINTING"},"job":{"progress":0}})"),
              "dashboard receives zero progress report");
        display=app.local_dashboard();
        check(display.printer.activity==pa::PrinterActivity::printing&&
              display.printer.progress_permille==0,"known zero progress is distinct from unknown");
        check(report(2,R"({"printer":{"state":"BUSY"}})"),"dashboard receives unknown report");
        display=app.local_dashboard();
        check(!display.printer.activity&&!display.printer.progress_permille,
              "unknown report clears both previous fields");
        check(report(3,R"({"printer":{"state":"PAUSED"},"job":{"progress":50}})"),
              "dashboard receives paused report");
        display=app.local_dashboard();
        check(display.printer.activity==pa::PrinterActivity::paused&&display.printer.progress_permille==500&&
              !display.history.heater_applied()&&!display.history.fan_rotation(),
              "fresh advisory is display-only");
        check(app.update_preferences({1,{false,0},true}).status==thm::ConfigStatus::committed,
              "disable dashboard using existing preference transaction");
        const auto disabled_reads=f.network_reads;
        display=app.local_dashboard();
        check(!display.enabled&&display.wifi==WifiConnectionState::unavailable&&
              !display.printer.provider&&!display.printer.activity&&!display.printer.progress_permille&&
              f.network_reads==disabled_reads,"disabled dashboard hides printer and does not query network");
        check(app.update_preferences({2,{true,1},true}).status==thm::ConfigStatus::committed,
              "enable dashboard using existing preference transaction");
        TcpPair pair;const int fd=pair.client;pair.client=-1;
        OwnedStream pending(fd);
        check(app.begin_printer_http(std::move(pending),{L::http,{2,1},1,4},1000000)&&
              app.step_printer_http()==PrinterHttpProgress::pending,
              "dashboard pending printer stream fixture");
        f.network_missing=true;
        display=app.local_dashboard();
        check(display.wifi==WifiConnectionState::retired&&app.wifi_setup_state()==R::committed&&
              !display.printer.provider&&!display.printer.activity&&!display.printer.progress_permille&&closed_fd(fd),
              "first dashboard loss observation clears advisory and pending stream, retains durable commit");
        f.network_missing=false;
        display=app.local_dashboard();
        check(display.wifi==WifiConnectionState::retired&&!display.printer.provider&&
              !display.printer.activity&&!display.printer.progress_permille,
              "dashboard never revives retired connection or advisory");
        prefs.missing=true;
        check(!app.local_dashboard().enabled&&app.local_stop()==thm::LocalStopStatus::delivered_mock,
              "missing preferences hide dashboard without affecting STOP");
        app.close();
        const auto closed_reads=prefs.reads;
        check(!app.local_dashboard().enabled&&prefs.reads==closed_reads,
              "closed dashboard inert");
    }
    {
        Fixture f;auto ports=f.ports();
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},ports);
        check(app.begin_wifi_setup(1,1,20,5000000,true)==R::testing,"active network gate fixture");
        f.trial_ready=true;
        check(app.confirm_wifi_setup(1,true)==R::committed&&app.select_printer(ports.network,config)&&
              app.begin_printer({2,1},1,5000000),"printer gets exact committed connection");
        f.id={3,1};
        check(!app.printer_view().network&&!app.begin_printer({3,1},2,5000000),
              "selected printer cannot bypass gate on new link");
        f.id={2,1};
        check(!app.begin_printer({2,1},3,5000000)&&
              app.local_stop()==thm::LocalStopStatus::delivered_mock,
              "retired gate cannot revive, local STOP independent");
    }
    for(unsigned observer=0;observer<3;++observer){
        Fixture f;auto ports=f.ports();
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},ports);
        check(app.begin_wifi_setup(1,1,20,5000000,true)==R::testing,"root network observer fixture");
        f.trial_ready=true;
        check(app.confirm_wifi_setup(1,true)==R::committed&&app.select_printer(ports.network,config)&&
              app.begin_printer({2,1},1,5000000),"root observer exact printer admission");
        TcpPair pair;const int fd=pair.client;pair.client=-1;
        OwnedStream pending(fd);
        check(app.begin_printer_http(std::move(pending),{L::http,{2,1},1,1},1000000)&&
              app.step_printer_http()==PrinterHttpProgress::pending,"root observer pending socket");
        // A healthy direct observation must not consume the pending stream.
        const bool healthy=observer==2?!app.select_printer(ports.network,config):
            observer==1?app.wifi_network_port().context!=nullptr:
            app.wifi_connection_state()==WifiConnectionState::admitted;
        check(healthy&&!closed_fd(fd),"healthy root observation preserves owned socket");
        f.id={3,1};
        const bool retired=observer==2?!app.select_printer(ports.network,config):
            observer==1?!app.wifi_network_port().context:
            app.wifi_connection_state()==WifiConnectionState::retired;
        check(retired&&closed_fd(fd),"first root observation closes pending socket on identity replacement");
        f.id={2,1};
        check(app.step_printer_http()==PrinterHttpProgress::refused&&!app.printer_view().network&&
              app.wifi_setup_state()==R::committed&&!app.thermal().heater.applied(),
              "root retirement sticky, no replay or thermal grant");
    }
    for(bool cleanup:{true,false}){
        Fixture f;auto ports=f.ports();
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},ports);
        check(app.begin_wifi_setup(1,1,20,5000000,true)==R::testing,"cleanup fixture");
        f.abort_ok=cleanup;
        const auto result=app.cancel_wifi_setup(1);
        check(result==(cleanup?R::canceled:R::unknown)&&f.aborts==1&&
              !app.select_printer(ports.network,config)&&
              app.begin_wifi_setup(2,1,30,5000000,true)==(cleanup?R::testing:R::refused)&&
              f.starts==(cleanup?2U:1U),
              "canceled storage does not prove restored network; only known cleanup permits new trial");
        if(cleanup){
            f.trial_ready=true;
            check(app.confirm_wifi_setup(2,true)==R::committed&&f.record==WifiProfileRecord{2,30}&&
                  app.select_printer(ports.network,config),"fresh confirmed trial recovers network use");
        }
    }
    {
        Fixture f;auto ports=f.ports();
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},ports);
        check(app.begin_wifi_setup(1,1,20,5000000,true)==R::testing,"close fixture");
        app.close();app.close();
        check(f.aborts==1&&!f.staged&&app.wifi_setup_state()==R::canceled&&
              !app.select_printer(ports.network,config)&&app.poll_wifi_setup()==R::refused,
              "close drains stage exactly once and retires root");
    }
    {
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1);
        check(app.begin_wifi_setup(1,1,20,5000000,true)==R::refused,"absent setup providers refuse");
        Fixture f;auto ports=f.ports();ports.network={};
        CandidateApplication missing_network({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,{}, {},ports);
        check(missing_network.begin_wifi_setup(1,1,20,5000000,true)==R::refused&&f.starts==0&&
              !missing_network.select_printer(f.ports().network,config),
              "partial configuration cannot stage or bypass admission");
    }
}
void application_printer_http_tests(){
    using namespace thm::qualification;
    using P=PrinterHttpProgress;
    using Provider=pa::PrinterProvider;
    // Direct exchange fault clock: the borrowed network provider may
    // return an exact old receipt after the operation budget has expired.
    struct Timing {
        std::optional<NetworkTick> fresh{10};
        unsigned reads{};
    };
    for(unsigned kind=0;kind<4;++kind){
        Timing timing;
        NetworkStatusPort network{&timing,[](void* p,std::optional<NetworkTick> now) noexcept -> std::optional<NetworkStatus>{
            ++static_cast<Timing*>(p)->reads;
            if(!now)return {};
            return NetworkStatus{LinkPhase::addressed,{1,1},*now,*now};
        }};
        PrinterHttpExchange exchange(network,&timing,[](void* p) noexcept{
            return static_cast<Timing*>(p)->fresh;
        });
        TcpPair pair;const int fd=pair.client;pair.client=-1;
        OwnedStream stream(fd);
        check(exchange.begin(std::move(stream),ReadOnlyQuery::prusalink_status,
              {L::http,{1,1},1,1},20,10),"HTTP post-provider clock fixture");
        timing.fresh=kind==0?std::optional<NetworkTick>{12}:
            kind==1?std::optional<NetworkTick>{20}:
            kind==2?std::optional<NetworkTick>{10}:std::nullopt;
        const auto result=exchange.step(11);
        std::array<char,192> bytes{};
        const auto n=recv(pair.server,bytes.data(),bytes.size(),MSG_DONTWAIT);
        if(kind==0){
            check(result==P::pending&&!closed_fd(fd)&&n>0&&timing.reads==2,
                  "fresh clock permits bounded send without additional network read");
        }else{
            check(result==P::refused&&closed_fd(fd)&&n<=0&&timing.reads==2&&
                  exchange.step(12)==P::refused,
                  "expiry regression or missing post-provider clock refuses before sending bytes");
        }
    }
    // Exercise the second clock sample of a single bounded send, would-block
    // receive, data receive or parsed EOF, while the pre-I/O sample is valid.
    for(unsigned phase=0;phase<4;++phase)for(unsigned kind=0;kind<4;++kind){
        struct Samples {
            std::optional<NetworkTick> post{};
            unsigned clocks{},networks{};
            bool inject{};
        } samples;
        NetworkStatusPort network{&samples,[](void* p,std::optional<NetworkTick> now) noexcept -> std::optional<NetworkStatus>{
            ++static_cast<Samples*>(p)->networks;
            if(!now)return {};
            return NetworkStatus{LinkPhase::addressed,{1,1},*now,*now};
        }};
        PrinterHttpExchange exchange(network,&samples,[](void* p) noexcept -> std::optional<NetworkTick>{
            auto& s=*static_cast<Samples*>(p);
            ++s.clocks;
            if(!s.inject)return 10;
            return s.clocks==1?std::optional<NetworkTick>{12}:s.post;
        });
        TcpPair pair;const int fd=pair.client;pair.client=-1;
        OwnedStream stream(fd);
        check(exchange.begin(std::move(stream),ReadOnlyQuery::prusalink_status,
              {L::http,{1,1},1,1},20,10),"HTTP post-I/O clock fixture");
        if(phase){
            std::array<char,192> request{};std::size_t used{};
            for(unsigned i=0;i<100;++i){
                if(exchange.step(10)!=P::pending)::thm::qualification::test_diagnostic::abort_at();
                if(pair.readable(pair.server)){
                    auto len=recv(pair.server,request.data()+used,request.size()-used,MSG_DONTWAIT);
                    if(len>0)used+=static_cast<std::size_t>(len);
                }
                if(std::string_view(request.data(),used).ends_with("\r\n\r\n"))break;
            }
            if(!std::string_view(request.data(),used).ends_with("\r\n\r\n"))::thm::qualification::test_diagnostic::abort_at();
        }
        if(phase>=2){
            constexpr std::string_view frame="HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Type: application/json\r\n\r\n{}";
            if(send(pair.server,frame.data(),frame.size(),MSG_NOSIGNAL)!=static_cast<ssize_t>(frame.size())||
               !pair.readable(fd))::thm::qualification::test_diagnostic::abort_at();
            if(phase==3){
                if(shutdown(pair.server,SHUT_WR)!=0)::thm::qualification::test_diagnostic::abort_at();
                // Drain every data segment before the deliberately faulty EOF turn.
                for(unsigned i=0;i<100;++i){
                    if(!pair.readable(fd))::thm::qualification::test_diagnostic::abort_at();
                    char c{};
                    const auto peek=recv(fd,&c,1,MSG_PEEK|MSG_DONTWAIT);
                    if(peek==0)break;
                    if(peek<0||exchange.step(10)!=P::pending)::thm::qualification::test_diagnostic::abort_at();
                }
                char c{};
                if(recv(fd,&c,1,MSG_PEEK|MSG_DONTWAIT)!=0)::thm::qualification::test_diagnostic::abort_at();
            }
        }
        const auto reads=samples.networks;
        samples.clocks=0;samples.inject=true;
        samples.post=kind==0?std::optional<NetworkTick>{13}:
            kind==1?std::optional<NetworkTick>{20}:
            kind==2?std::optional<NetworkTick>{11}:std::nullopt;
        const auto result=exchange.step(11);
        check(samples.clocks==2&&samples.networks==reads+1,
              "HTTP I/O samples post-work clock without a second network callback");
        if(kind==0){
            check(result==(phase==3?P::delivered:P::pending)&&closed_fd(fd)==(phase==3),
                  "fresh post-I/O clock preserves progress and ownership");
            const auto payload=exchange.take(13);
            check(payload.has_value()==(phase==3)&&(!payload||
                  std::string_view(reinterpret_cast<const char*>(payload->bytes.data()),payload->size)==
                  "HTTP/1.1 200 OK\r\nContent-Length: 2\r\nContent-Type: application/json\r\n\r\n{}"),
                  "only valid parsed EOF exposes its bounded body");
        }else{
            check(result==P::refused&&closed_fd(fd)&&!exchange.take(13)&&exchange.step(13)==P::refused,
                  "post-I/O expiry regression or loss retires socket and result");
        }
    }
    // A valid pre-setup clock is insufficient to admit a transferred stream
    // or a newly connecting socket. The last sample is after all setup.
    for(unsigned local=0;local<2;++local)for(unsigned kind=0;kind<4;++kind){
        struct AdmissionClock {
            std::optional<NetworkTick> post{};
            unsigned calls{},networks{},limit{};
        } clock;
        clock.limit=local?3U:2U;
        clock.post=kind==0?std::optional<NetworkTick>{14}:
            kind==1?std::optional<NetworkTick>{20}:
            kind==2?std::optional<NetworkTick>{11}:std::nullopt;
        NetworkStatusPort network{&clock,[](void* p,std::optional<NetworkTick> now) noexcept -> std::optional<NetworkStatus>{
            ++static_cast<AdmissionClock*>(p)->networks;
            if(!now)return {};
            return NetworkStatus{LinkPhase::addressed,{1,1},*now,*now};
        }};
        PrinterHttpExchange exchange(network,&clock,[](void* p) noexcept -> std::optional<NetworkTick>{
            auto& c=*static_cast<AdmissionClock*>(p);
            ++c.calls;
            if(c.calls<c.limit)return static_cast<NetworkTick>(11+c.calls);
            return c.post;
        });
        const SessionToken token{L::http,{1,1},1,1};
        // No external peer; either transfer an existing pair or admit one
        // nonblocking local connection. The listener itself is RAII-owned.
        std::optional<TcpPair> pair;
        std::optional<OwnedStream> listener_owner,peer_owner;
        int peer=-1,fd=-1;
        bool begun=false;
        if(local){
            const int listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
            listener_owner.emplace(listener);
            sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
            socklen_t len=sizeof(addr);
            if(listener<0||bind(listener,reinterpret_cast<sockaddr*>(&addr),len)||listen(listener,1)||
               getsockname(listener,reinterpret_cast<sockaddr*>(&addr),&len))::thm::qualification::test_diagnostic::abort_at();
            begun=exchange.begin_local(ntohs(addr.sin_port),ReadOnlyQuery::prusalink_status,token,20,10);
            pollfd ready{listener,POLLIN,0};
            if(poll(&ready,1,500)<=0)::thm::qualification::test_diagnostic::abort_at();
            peer=accept(listener,nullptr,nullptr);
            if(peer<0)::thm::qualification::test_diagnostic::abort_at();
            peer_owner.emplace(peer);
        }else{
            pair.emplace();
            fd=pair->client;pair->client=-1;peer=pair->server;
            begun=exchange.begin(OwnedStream(fd),ReadOnlyQuery::prusalink_status,token,20,10);
        }
        check(begun==(kind==0)&&clock.calls==clock.limit&&clock.networks==1,
              "HTTP admission requires a fresh post-setup clock without another provider callback");
        if(kind==0){
            const bool progressing=local?exchange.step(14)==P::pending:!closed_fd(fd);
            char c{};
            const auto count=recv(peer,&c,1,MSG_DONTWAIT);
            const bool no_bytes=count<0&&(errno==EAGAIN||errno==EWOULDBLOCK);
            check(progressing&&no_bytes&&!exchange.take(14),
                  "valid admission preserves owner and connector turn emits no HTTP bytes");
            exchange.cancel();
        }else{
            check(!exchange.take(14)&&exchange.step(14)==P::refused&&clock.networks==1&&
                  (local||closed_fd(fd)),
                  "post-setup clock fault retires admission and cannot retry or publish");
        }
        pollfd closed{peer,POLLIN,0};char c{};
        check(poll(&closed,1,500)>0&&recv(peer,&c,1,MSG_DONTWAIT)==0,
              "admission refusal or cancellation closes the owned peer without HTTP data");
    }
    for(unsigned kind=0;kind<3;++kind){
        const bool lose_link=kind==1,snapmaker=kind==2;
        NetworkStatusOwner wifi(10000000);
        struct TokenSource {
            NetworkStatusPort original;
            std::string secret{"01234567-89ab-cdef-0123-456789abcdef"};
            bool mutate{};
        } source{wifi.port()};
        NetworkStatusPort network{&source,[](void* p,std::optional<NetworkTick> now) noexcept{
            auto& s=*static_cast<TokenSource*>(p);
            if(s.mutate)s.secret[0]='f'; // valid alternative token, never accepted for this operation
            return s.original.current(now);
        }};
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1);
        const pa::AdvisoryConfig config{{snapmaker?Provider::snapmaker:Provider::prusa,11,22},true,true,false,10000000,0,0};
        const auto tick=platform_monotonic_tick();if(!tick)::thm::qualification::test_diagnostic::abort_at();
        constexpr NetworkIdentity id{1,1};
        const SessionToken token{L::http,id,1,1};
        check(wifi.submit({id,1,*tick,LinkPhase::addressed},tick)&&app.select_printer(network,config,{},
              snapmaker?SnapmakerProfile::legacy_printing_only:SnapmakerProfile::unconfirmed)&&
              app.begin_printer(id,1,5000000),"explicit local connector fixture");
        const int listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);OwnedStream listener_owner(listener);
        sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        socklen_t len=sizeof(addr);
        if(listener<0||bind(listener,reinterpret_cast<sockaddr*>(&addr),len)||listen(listener,1)||
           getsockname(listener,reinterpret_cast<sockaddr*>(&addr),&len))::thm::qualification::test_diagnostic::abort_at();
        const auto port=ntohs(addr.sin_port);
        pollfd readiness{listener,POLLIN,0};
        const std::string_view secret=snapmaker?std::string_view(source.secret):std::string_view{};
        check(!app.begin_local_printer_http(port,token,1000000,false,secret)&&
              !app.begin_local_printer_http(port,{L::http,{2,1},1,1},1000000,true,secret)&&
              !app.begin_local_printer_http(0,token,1000000,true,secret)&&
              !app.begin_local_printer_http(port,token,1000000,true,snapmaker?"invalid":"01234567-89ab-cdef-0123-456789abcdef")&&
              poll(&readiness,1,0)==0,
              "local connector refuses unapproved, foreign identity, zero port or invalid token before connect");
        source.mutate=snapmaker;
        check(app.begin_local_printer_http(port,token,1000000,true,secret)&&
              !app.begin_local_printer_http(port,token,1000000,true,secret)&&poll(&readiness,1,500)>0,
              "one owned local connection under original operation deadline");
        if(snapmaker)check(source.secret[0]=='f',"borrowed provider mutated caller token after snapshot");
        const int peer=accept(listener,nullptr,nullptr);OwnedStream peer_owner(peer);
        if(peer<0)::thm::qualification::test_diagnostic::abort_at();
        if(lose_link){
            const auto now=platform_monotonic_tick();if(!now)::thm::qualification::test_diagnostic::abort_at();
            check(wifi.submit({{2,1},2,*now,LinkPhase::addressed},now)&&!app.printer_view().network&&
                  app.step_printer_http()==P::refused,"link loss retires pending connect before HTTP send");
            pollfd readable{peer,POLLIN,0};char byte{};
            check(poll(&readable,1,500)>0&&recv(peer,&byte,1,MSG_DONTWAIT)==0,
                  "pending connector closed without request bytes");
            continue;
        }
        std::array<char,192> request{};std::size_t used{};
        for(unsigned i=0;i<100&&used<request.size();++i){
            if(app.step_printer_http()!=P::pending)break;
            const auto n=recv(peer,request.data()+used,request.size()-used,MSG_DONTWAIT);
            if(n>0)used+=static_cast<std::size_t>(n);
            if(std::string_view(request.data(),used).ends_with("\r\n\r\n"))break;
            std::this_thread::yield();
        }
        const auto expected=std::string(snapmaker?
            "GET /api/v1/status?token=01234567-89ab-cdef-0123-456789abcdef HTTP/1.1\r\nHost: 127.0.0.1:":
            "GET /api/v1/status HTTP/1.1\r\nHost: 127.0.0.1:")+std::to_string(port)+
            "\r\nAccept: application/json\r\nConnection: close\r\n\r\n";
        check(std::string_view(request.data(),used)==expected,"local connector emits exact fixed query to selected port");
        const std::string_view body=snapmaker?R"({"status":"RUNNING","printStatus":"Printing","progress":0.5})":
            R"({"printer":{"state":"PRINTING"},"job":{"progress":50}})";
        const auto frame=std::string("HTTP/1.1 200 OK\r\nContent-Length: ")+std::to_string(body.size())+
            "\r\nContent-Type: application/json\r\n\r\n"+std::string(body);
        if(send(peer,frame.data(),frame.size(),MSG_NOSIGNAL)!=static_cast<ssize_t>(frame.size())||shutdown(peer,SHUT_WR)!=0)::thm::qualification::test_diagnostic::abort_at();
        auto result=P::pending;
        for(unsigned i=0;i<100&&result==P::pending;++i){result=app.step_printer_http();std::this_thread::yield();}
        const auto view=app.printer_view();
        check(result==P::delivered&&view.observation.progress_permille&&view.observation.progress_permille->value==500&&
              !app.thermal().heater.applied(),"local connect through parsed advisory without thermal authority");
    }
    for(const auto provider:{Provider::prusa,Provider::klipper,Provider::snapmaker}){
        NetworkStatusOwner wifi(10000000);
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1);
        const pa::AdvisoryConfig config{{provider,11,22},true,true,false,10000000,0,0};
        const auto tick=platform_monotonic_tick();if(!tick)::thm::qualification::test_diagnostic::abort_at();
        constexpr NetworkIdentity id{1,1};
        const bool snapmaker=provider==Provider::snapmaker;
        check(wifi.submit({id,1,*tick,LinkPhase::addressed},tick)&&app.select_printer(wifi.port(),config,{},
              snapmaker?SnapmakerProfile::legacy_printing_only:SnapmakerProfile::unconfirmed)&&
              app.begin_printer(id,1,5000000),"HTTP provider explicit bounded session");
        // Moonraker's remote event time must strictly advance within the
        // session. A third response intentionally replays the second.
        for(std::uint64_t operation=1;operation<=(provider==Provider::klipper?3U:2U);++operation){
        TcpPair pair;const int fd=pair.client;pair.client=-1;
        OwnedStream incoming(fd);
        const SessionToken token{L::http,id,1,operation};
        constexpr std::string_view fake_token="01234567-89ab-cdef-0123-456789abcdef";
        check(!app.begin_printer_http(std::move(incoming),token,1000000,snapmaker?std::string_view{}:fake_token)&&incoming.valid(),
              "token required only for selected Snapmaker provider");
        const auto secret=snapmaker?fake_token:std::string_view{};
        auto wrong=token;wrong.network={2,1};
        check(!app.begin_printer_http(std::move(incoming),wrong,1000000,secret)&&incoming.valid(),
              "wrong network cannot transfer HTTP socket");
        wrong=token;wrong.session=2;
        check(!app.begin_printer_http(std::move(incoming),wrong,1000000,secret)&&incoming.valid(),
              "cannot replace a live bounded session");
        if(operation==2)check(!app.begin_printer_http(std::move(incoming),{L::http,id,1,1},1000000,secret)&&
              incoming.valid()&&app.printer_view().revisions.activity==1,
              "replayed operation refuses without consuming socket or prior report");
        check(app.begin_printer_http(std::move(incoming),token,1000000,secret)&&!incoming.valid()&&
              app.step_printer_http()==P::pending,"HTTP stream transferred, no synchronous read");
        std::array<char,192> request{};std::size_t used{};
        // A stream write/read may be partial. Collect only the bounded
        // request until its header terminator, advancing the same exchange.
        for(unsigned i=0;i<100&&used<request.size();++i){
            const auto len=recv(pair.server,request.data()+used,request.size()-used,MSG_DONTWAIT);
            if(len>0)used+=static_cast<std::size_t>(len);
            if(std::string_view(request.data(),used).ends_with("\r\n\r\n"))break;
            if(app.step_printer_http()!=P::pending)break;
            std::this_thread::yield();
        }
        const auto path=snapmaker?"GET /api/v1/status?token=01234567-89ab-cdef-0123-456789abcdef HTTP/1.1\r\n":
            provider==Provider::prusa?"GET /api/v1/status HTTP/1.1\r\n":"GET /printer/objects/query?webhooks=state&print_stats=state&virtual_sdcard=progress HTTP/1.1\r\n";
        const std::string_view received(request.data(),used);
        check(received.starts_with(path)&&received.ends_with("\r\n\r\n")&&
              app.step_printer_http()==P::pending,"exact fixed query; no reply remains pending");
        const std::string_view body=snapmaker?R"({"status":"RUNNING","printStatus":"Printing","progress":0.5})":
            provider==Provider::prusa?R"({"printer":{"state":"PRINTING"},"job":{"progress":50}})":
            operation==1?R"({"result":{"eventtime":1,"status":{"webhooks":{"state":"ready"},"print_stats":{"state":"printing"},"virtual_sdcard":{"progress":0.5}}}})":
            R"({"result":{"eventtime":2,"status":{"webhooks":{"state":"ready"},"print_stats":{"state":"printing"},"virtual_sdcard":{"progress":0.5}}}})";
        const auto frame=std::string("HTTP/1.1 200 OK\r\nContent-Length: ")+std::to_string(body.size())+
            "\r\nContent-Type: application/json\r\n\r\n"+std::string(body);
        if(send(pair.server,frame.data(),frame.size(),MSG_NOSIGNAL)!=static_cast<ssize_t>(frame.size())||
           shutdown(pair.server,SHUT_WR)!=0)::thm::qualification::test_diagnostic::abort_at();
        auto result=P::pending;
        for(unsigned i=0;i<100&&result==P::pending;++i){
            result=app.step_printer_http();
            if(result==P::pending)std::this_thread::yield();
        }
        const auto view=app.printer_view();
        if(provider==Provider::klipper&&operation==3){
            check(result==P::refused&&closed_fd(fd)&&!view.network&&
                  app.step_printer_http()==P::refused&&!app.thermal().heater.applied(),
                  "duplicate Moonraker remote event time retires the exact session");
        }else{
            check(result==P::delivered&&closed_fd(fd)&&view.observation.progress_permille&&
                  view.observation.progress_permille->value==500&&view.revisions.activity==operation&&
                  app.step_printer_http()==P::refused&&!app.thermal().heater.applied(),
                  "EOF delivers next passive report within original session");
        }
        }
    }
    for(unsigned kind=0;kind<3;++kind){
        NetworkStatusOwner wifi(10000000);
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1);
        const pa::AdvisoryConfig config{{Provider::prusa,11,22},true,true,false,10000000,0,0};
        const auto tick=platform_monotonic_tick();if(!tick)::thm::qualification::test_diagnostic::abort_at();
        constexpr NetworkIdentity id{1,1};constexpr SessionToken token{L::http,id,1,1};
        check(wifi.submit({id,1,*tick,LinkPhase::addressed},tick)&&app.select_printer(wifi.port(),config),"failure fixture");
        TcpPair pair;const int fd=pair.client;pair.client=-1;
        OwnedStream stream(fd);
        check(app.begin_printer_http(std::move(stream),token,1000000)&&app.step_printer_http()==P::pending,"pending HTTP fixture");
        if(kind==0){
            NetworkOwnerLoop loop(app,10000,20000);
            const auto turn=loop.dispatch(true);
            check(turn.turn&&turn.turn->wifi==WifiConnectionState::unconfigured&&turn.turn->printer_http==P::pending&&
                  !turn.turn->service_running&&turn.turn->cleanup_deadline&&turn.wake&&!closed_fd(fd),
                  "unconfigured printer-only fixture is scheduled without admitting Wi-Fi");
            check(app.local_stop()==thm::LocalStopStatus::delivered_mock,"STOP during pending HTTP");
        }else if(kind==1){
            const auto now=platform_monotonic_tick();if(!now)::thm::qualification::test_diagnostic::abort_at();
            check(wifi.submit({{2,1},1,*now,LinkPhase::addressed},now),"network changes during pending HTTP");
            check(!app.printer_view().network&&closed_fd(fd),
                  "first passive view of changed network closes pending socket without a transport step");
        }else{
            std::array<char,session_capacity+1> over{};over.fill('x');
            if(send(pair.server,over.data(),over.size(),MSG_NOSIGNAL)!=static_cast<ssize_t>(over.size())||
               shutdown(pair.server,SHUT_WR)!=0)::thm::qualification::test_diagnostic::abort_at();
        }
        auto result=app.step_printer_http();
        for(unsigned i=0;i<100&&result==P::pending;++i){result=app.step_printer_http();std::this_thread::yield();}
        check(result==P::refused&&closed_fd(fd)&&!app.printer_view().network,
              "STOP, link change or overlength refuses and closes stream");
    }
}
void passive_printer_field_age_tests(){
    using namespace thm::qualification;
    using P=pa::PrinterProvider;using A=pa::PrinterActivity;
    constexpr NetworkTick age=250000,session_budget=5000000,http_budget=1000000;
    constexpr NetworkIdentity id{1,1};
    constexpr std::string_view known=R"({"printer":{"state":"PRINTING"},"job":{"progress":0}})";
    constexpr std::string_view unknown=R"({"printer":{"state":"BUSY"}})";
    // The native result carries original field timestamps; the local
    // dashboard consumes only value/unknown. Exercise both surfaces, with
    // a still-live session and, on the dashboard path, an owned HTTP stream.
    for(unsigned kind=0;kind<3;++kind)for(bool late:{false,true}){
        const bool dashboard=kind==2,explicit_unknown=kind==1;
        NetworkStatusOwner wifi(10000000);
        struct Probe {
            NetworkStatusOwner* source;
            unsigned reads{};
            bool armed{},delay{};
            std::optional<NetworkTick> entered{},finished{};
            std::optional<NetworkStatus> receipt{};
        } probe{&wifi};
        NetworkStatusPort borrowed{&probe,[](void* p,std::optional<NetworkTick> tick) noexcept {
            auto& x=*static_cast<Probe*>(p);++x.reads;
            const auto report=x.source->current(tick);
            if(x.armed){
                x.armed=false;x.entered=tick;x.receipt=report;
                if(x.delay)std::this_thread::sleep_for(std::chrono::microseconds(age+10000));
                x.finished=platform_monotonic_tick();
            }
            return report;
        }};
        thm::MockConfigRecord preference{thm::mock_config_schema,1,{true,1}};
        const CandidateLocalStorage local{{&preference,[](void* p) noexcept -> thm::ConfigRead {
            return {thm::ConfigReadStatus::record,*static_cast<thm::MockConfigRecord*>(p)};
        },[](void*,thm::MockConfigRecord const&,thm::MockConfigRecord const&) noexcept {
            return thm::ConfigCommit::not_committed;
        }},{},0};
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1,local);
        const pa::AdvisoryConfig config{{P::prusa,11,22},true,true,false,age,0,0};
        const auto started=platform_monotonic_tick();if(!started)::thm::qualification::test_diagnostic::abort_at();
        check(wifi.submit({id,1,*started,LinkPhase::addressed},started)&&app.select_printer(borrowed,config)&&
              app.begin_printer(id,1,session_budget),"passive field age selected session");
        auto submit=[&](std::uint64_t op,std::string_view body){
            const auto frame=std::string("HTTP/1.1 200 OK\r\nContent-Length: ")+std::to_string(body.size())+
                "\r\nContent-Type: application/json\r\n\r\n"+std::string(body);
            return app.submit_printer({L::http,id,1,op},
                {reinterpret_cast<const std::uint8_t*>(frame.data()),frame.size()},http_budget);
        };
        check(submit(1,explicit_unknown?unknown:known),"passive field age parsed report");
        const auto original=app.printer_view();
        if(!original.observation.activity||!original.observation.progress_permille)::thm::qualification::test_diagnostic::abort_at();
        const auto observed=original.observation.activity->observed_at;
        check(original.observation.progress_permille->observed_at==observed&&
              original.revisions.activity==1&&original.revisions.progress==1&&
              (explicit_unknown?(!original.observation.activity->value&&!original.observation.progress_permille->value):
                (original.observation.activity->value==A::printing&&original.observation.progress_permille->value==0)),
              "initial field evidence distinguishes unknown and zero");
        std::optional<TcpPair> pair;int fd=-1;
        std::optional<NetworkTick> http_started;
        if(dashboard){
            pair.emplace();fd=pair->client;pair->client=-1;
            http_started=platform_monotonic_tick();
            check(app.begin_printer_http(OwnedStream(fd),{L::http,id,1,2},http_budget)&&!closed_fd(fd),
                  "field age dashboard owns live transport");
        }
        const auto reads=probe.reads;probe.armed=true;probe.delay=late;
        if(dashboard){
            const auto display=app.local_dashboard();
            check(display.enabled&&display.wifi==WifiConnectionState::unconfigured&&display.printer.provider==P::prusa&&
                  (late?(!display.printer.activity&&!display.printer.progress_permille):
                        (display.printer.activity==A::printing&&display.printer.progress_permille==0)),
                  "dashboard must not publish stale fields even without timestamps");
        }else{
            const auto report=app.printer_view();
            check(report.network==id&&report.lane==L::http&&report.observation.identity==original.observation.identity&&
                  report.observation.evaluated_at==probe.entered&&!report.observation.chamber_milli_c&&
                  !report.revisions.chamber,
                  "field age preserves session, entry evaluation and unsupported chamber");
            check(late?(!report.observation.activity&&!report.observation.progress_permille&&
                        !report.revisions.activity&&!report.revisions.progress):
                       (report.observation.activity&&report.observation.progress_permille&&
                        report.observation.activity->observed_at==observed&&report.observation.progress_permille->observed_at==observed&&
                        report.observation.activity->value==original.observation.activity->value&&
                        report.observation.progress_permille->value==original.observation.progress_permille->value&&
                        report.revisions.activity==1&&report.revisions.progress==1),
                  "only expired fields and their revisions disappear; timely unknown/zero and timestamps remain");
        }
        check(probe.entered&&probe.finished&&probe.receipt&&addressed_identity(probe.receipt,probe.entered)==id&&
              *probe.entered>=observed&&*probe.entered-observed<=age&&
              (late?*probe.finished-observed>age:*probe.finished-observed<=age)&&
              *probe.finished<*started+session_budget&&(!dashboard||(http_started&&*probe.finished<*http_started+http_budget))&&
              probe.reads==reads+1,"actual field cutoff only, one valid borrowed receipt and live transport budgets");
        if(dashboard){
            char byte{};const auto count=recv(pair->server,&byte,1,MSG_DONTWAIT);
            check(!closed_fd(fd)&&count<0&&(errno==EAGAIN||errno==EWOULDBLOCK),
                  "field age alone retains owned HTTP without sending or retiring it");
        }else{
            check(submit(2,known),"same live session accepts genuinely newer observation after field age check");
            const auto next=app.printer_view();
            check(next.observation.activity&&next.observation.progress_permille&&
                  next.observation.activity->value==A::printing&&next.observation.progress_permille->value==0&&
                  next.observation.activity->observed_at>observed&&next.revisions.activity==2&&next.revisions.progress==2,
                  "genuine newer report restores known fields without implicit session restart");
        }
    }
}
void application_printer_tests(){
    using namespace thm::qualification;
    using P=pa::PrinterProvider;using A=pa::PrinterActivity;
    struct Case {P provider;std::string_view body;TransportLane lane;};
    constexpr std::array cases{
        Case{P::bambu,R"({"print":{"command":"push_status","gcode_state":"RUNNING","mc_percent":50}})",TransportLane::mqtt},
        Case{P::klipper,R"({"result":{"eventtime":1,"status":{"webhooks":{"state":"ready"},"print_stats":{"state":"printing"},"virtual_sdcard":{"progress":0.5}}}})",TransportLane::http},
        Case{P::prusa,R"({"printer":{"state":"PRINTING"},"job":{"progress":50}})",TransportLane::http},
        Case{P::snapmaker,R"({"status":"RUNNING","printStatus":"Printing","progress":0.5})",TransportLane::http}};
    for(auto const& test:cases){
        NetworkStatusOwner wifi(10000000);
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1);
        const pa::AdvisoryConfig config{{test.provider,11,22},true,true,false,10000000,0,0};
        auto bad=config;bad.chamber_supported=true;
        const std::string_view serial=test.provider==P::bambu?"ABC123":"";
        const auto profile=test.provider==P::snapmaker?SnapmakerProfile::legacy_printing_only:SnapmakerProfile::unconfirmed;
        check(!app.select_printer(wifi.port(),bad,serial,profile)&&
              app.select_printer(wifi.port(),config,serial,profile)&&
              !app.select_printer(wifi.port(),config,serial,profile)&&
              !app.begin_printer({1,1},1,1000000),"one selected passive provider, no implicit network");
        const auto now=platform_monotonic_tick();
        if(!now)::thm::qualification::test_diagnostic::abort_at();
        constexpr NetworkIdentity id{1,1};
        check(wifi.submit({id,1,*now,LinkPhase::addressed},now)&&
              app.begin_printer(id,1,5000000),"explicit application printer session");
        auto frame_for=[&](std::string_view body){
            if(test.lane==TransportLane::http)
                return std::string("HTTP/1.1 200 OK\r\nContent-Length: ")+std::to_string(body.size())+
                    "\r\nContent-Type: application/json\r\n\r\n"+std::string(body);
            constexpr std::string_view topic="device/ABC123/report";
            const auto length=2+topic.size()+body.size();
            std::string frame(1,static_cast<char>(0x30));
            if(length>=128){
                frame.push_back(static_cast<char>((length%128)|0x80));
                frame.push_back(static_cast<char>(length/128));
            }else frame.push_back(static_cast<char>(length));
            frame.push_back(0);frame.push_back(static_cast<char>(topic.size()));
            frame.append(topic);frame.append(body);return frame;
        };
        auto send=[&](SessionToken token,std::string_view body){
            const auto frame=frame_for(body);
            return app.submit_printer(token,{reinterpret_cast<std::uint8_t const*>(frame.data()),frame.size()},1000000);
        };
        SessionToken token{test.lane,id,1,1};
        auto wrong=token;wrong.lane=test.lane==TransportLane::http?TransportLane::mqtt:TransportLane::http;
        check(!send(wrong,test.body)&&send(token,test.body)&&!send(token,test.body),
              "exact protocol lane, bounded frame, one use");
        const auto report=app.printer_view();
        check(report.network==id&&report.lane==test.lane&&report.observation.identity&&
              report.observation.identity->source==config.source&&
              report.observation.activity&&report.observation.activity->value==A::printing&&
              report.observation.progress_permille&&report.observation.progress_permille->value==500&&
              !report.observation.chamber_milli_c&&report.revisions.activity==1&&
              app.mode().stop_asserted()&&!app.mode().ready&&!app.thermal().heater.applied()&&
              !app.thermal().fan.applied()&&!app.running(),"passive provider cannot grant thermal or service authority");
        check(app.local_stop()==thm::LocalStopStatus::delivered_mock&&
              app.printer_view().observation.identity==report.observation.identity,
              "STOP independent of passive printer observation");
        ++token.operation;
        check(!send(token,"{bad")&&!app.printer_view().network&&
              !app.begin_printer(id,2,1000000),"malformed started frame terminally retires provider");
        app.close();
        check(!app.printer_view().network&&!app.select_printer(wifi.port(),config,serial,profile)&&
              !app.begin_printer(id,3,1000000)&&!send(token,test.body),"closed application denies printer input");
    }
    // Passive view with a valid original network receipt that returns
    // after either the existing session or a shorter owned HTTP deadline.
    // A previously delivered advisory must not escape; no second network
    // callback, synthetic loss, or automatic restart may be introduced.
    for(bool pending:{false,true})for(bool late:{false,true}){
        constexpr NetworkTick budget=750000;
        constexpr NetworkIdentity id{1,1};
        NetworkStatusOwner wifi(10000000);
        struct ViewProbe {
            NetworkStatusOwner* source;
            unsigned reads{};
            bool armed{},delay{};
            std::optional<NetworkTick> entered{},finished{};
            std::optional<NetworkStatus> receipt{};
        } probe{&wifi};
        NetworkStatusPort borrowed{&probe,[](void* p,std::optional<NetworkTick> tick) noexcept {
            auto& x=*static_cast<ViewProbe*>(p);++x.reads;
            const auto report=x.source->current(tick);
            if(x.armed){
                x.armed=false;x.entered=tick;x.receipt=report;
                if(x.delay)std::this_thread::sleep_for(std::chrono::microseconds(760000));
                x.finished=platform_monotonic_tick();
            }
            return report;
        }};
        CandidatePrinter printer;
        const pa::AdvisoryConfig config{{P::prusa,11,22},true,true,false,10000000,0,0};
        const auto started=platform_monotonic_tick();if(!started)::thm::qualification::test_diagnostic::abort_at();
        check(wifi.submit({id,1,*started,LinkPhase::addressed},started)&&printer.select(borrowed,config)&&
              printer.begin(id,1,pending?5000000:budget),"passive view deadline fixture selected session");
        auto lower=started,upper=platform_monotonic_tick();
        constexpr std::string_view body=R"({"printer":{"state":"PRINTING"},"job":{"progress":50}})";
        const auto frame=std::string("HTTP/1.1 200 OK\r\nContent-Length: ")+std::to_string(body.size())+
            "\r\nContent-Type: application/json\r\n\r\n"+std::string(body);
        const SessionToken token{L::http,id,1,1};
        check(printer.submit(token,{reinterpret_cast<const std::uint8_t*>(frame.data()),frame.size()},100000)&&
              printer.view().observation.progress_permille.has_value(),"passive view fixture has actual prior advisory");
        std::optional<TcpPair> pair;int fd=-1;
        if(pending){
            pair.emplace();fd=pair->client;pair->client=-1;
            lower=platform_monotonic_tick();
            const bool begun=printer.begin_http(OwnedStream(fd),{L::http,id,1,2},budget);
            upper=platform_monotonic_tick();
            check(begun&&!closed_fd(fd),"passive view owns a shorter HTTP operation before read");
        }
        const auto reads=probe.reads;
        probe.armed=true;probe.delay=late;
        const auto view=printer.view();
        check(lower&&upper&&probe.entered&&probe.finished&&probe.receipt&&
              addressed_identity(probe.receipt,probe.entered)==id&&*probe.entered<*lower+budget&&
              (late?*probe.finished>=*upper+budget:*probe.finished<*lower+budget)&&probe.reads==reads+1,
              "passive view used one valid original witness within or crossing exact deadline bounds");
        check(late?(!view.network&&!view.lane&&!view.observation.identity&&!view.observation.evaluated_at&&
                    !view.observation.activity&&!view.observation.progress_permille&&!view.observation.chamber_milli_c&&
                    !view.revisions.activity&&!view.revisions.progress&&!view.revisions.chamber):
                   (view.network==id&&view.lane==L::http&&view.observation.identity&&
                    view.observation.activity&&view.observation.activity->value==A::printing&&
                    view.observation.progress_permille&&view.observation.progress_permille->value==500&&
                    view.revisions.activity==1&&view.revisions.progress==1),
              "late passive result has no advisory or stale revisions; timely report is unchanged");
        if(pending){
            char byte{};const auto count=recv(pair->server,&byte,1,MSG_DONTWAIT);
            check(late?(closed_fd(fd)&&count==0):(!closed_fd(fd)&&count<0&&(errno==EAGAIN||errno==EWOULDBLOCK)),
                  "late passive view closes owned HTTP before any send; timely view preserves pending socket");
        }
        if(late){
            const auto before=probe.reads;
            const auto closed=printer.view();
            check(!closed.network&&!closed.lane&&!closed.observation.identity&&!closed.observation.evaluated_at&&
                  !closed.observation.activity&&!closed.observation.progress_permille&&!closed.observation.chamber_milli_c&&
                  !closed.revisions.activity&&!closed.revisions.progress&&!closed.revisions.chamber&&
                  printer.step_http()==PrinterHttpProgress::refused&&!printer.begin(id,2,1000000)&&probe.reads==before,
                  "late passive view terminally retires only selected provider without retries or reads");
        }
        const auto after=platform_monotonic_tick();
        check(after&&addressed_identity(wifi.current(after),after)==id,
              "passive deadline disposition preserves shared live network");
        if(pending&&!late)printer.cancel_http();
    }
    // Ordinary expiry already visible at entry is not a crossed callback
    // cutoff. Preserve the explicit higher-ID renewal contract if no HTTP
    // transport is owned; never restart the session automatically.
    {
        constexpr NetworkIdentity id{1,1};NetworkStatusOwner wifi(10000000);
        CandidatePrinter printer;
        const auto now=platform_monotonic_tick();if(!now)::thm::qualification::test_diagnostic::abort_at();
        const pa::AdvisoryConfig config{{P::prusa,11,22},true,true,false,10000000,0,0};
        check(wifi.submit({id,1,*now,LinkPhase::addressed},now)&&printer.select(wifi.port(),config)&&
              printer.begin(id,1,100000),"passive view already-expired session control");
        std::this_thread::sleep_for(std::chrono::microseconds(110000));
        check(!printer.view().network&&!printer.view().observation.identity&&
              printer.begin(id,2,1000000)&&printer.view().network==id,
              "ordinary expired session allows only explicit higher-ID renewal without owned HTTP");
    }
    // A complete provider notification can return its original valid
    // network receipt even after the operation's absolute deadline.
    // Cover the common submit gate directly and via the owned HTTP EOF path.
    for(unsigned http=0;http<2;++http)for(unsigned late=0;late<2;++late){
        constexpr NetworkTick duration=500000;
        constexpr NetworkIdentity id{1,1};
        NetworkStatusOwner wifi(10000000);
        struct CompletionProbe {
            NetworkStatusOwner* network;
            unsigned reads{},delay_at{};
            bool expired{};
        } probe{&wifi};
        NetworkStatusPort borrowed{&probe,[](void* p,std::optional<NetworkTick> tick) noexcept {
            auto& x=*static_cast<CompletionProbe*>(p);
            if(++x.reads==x.delay_at&&tick){
                // Delay only the final nested notification observation.
                // Return the original receipt, not a synthetic network loss.
                std::this_thread::sleep_for(std::chrono::microseconds(510000));
                const auto after=platform_monotonic_tick();
                x.expired=after&&*after>=*tick+500000;
            }
            return x.network->current(tick);
        }};
        CandidatePrinter printer;
        const pa::AdvisoryConfig config{{P::prusa,11,22},true,true,false,10000000,0,0};
        const auto tick=platform_monotonic_tick();if(!tick)::thm::qualification::test_diagnostic::abort_at();
        check(wifi.submit({id,1,*tick,LinkPhase::addressed},tick)&&printer.select(borrowed,config)&&
              printer.begin(id,1,5000000),"provider completion deadline fixture");
        constexpr std::string_view body=R"({"printer":{"state":"PRINTING"},"job":{"progress":50}})";
        const auto frame=std::string("HTTP/1.1 200 OK\r\nContent-Length: ")+std::to_string(body.size())+
            "\r\nContent-Type: application/json\r\n\r\n"+std::string(body);
        const SessionToken token{L::http,id,1,1};
        bool delivered=false;
        int fd=-1;
        std::optional<TcpPair> pair;
        const unsigned completion_reads=http?11U:9U;
        if(http){
            pair.emplace();fd=pair->client;pair->client=-1;
            if(!printer.begin_http(OwnedStream(fd),token,duration))::thm::qualification::test_diagnostic::abort_at();
            std::array<char,192> request{};std::size_t used{};
            for(unsigned i=0;i<100;++i){
                if(printer.step_http()!=PrinterHttpProgress::pending)::thm::qualification::test_diagnostic::abort_at();
                if(pair->readable(pair->server)){
                    const auto count=recv(pair->server,request.data()+used,request.size()-used,MSG_DONTWAIT);
                    if(count>0)used+=static_cast<std::size_t>(count);
                }
                if(std::string_view(request.data(),used).ends_with("\r\n\r\n"))break;
            }
            if(!std::string_view(request.data(),used).ends_with("\r\n\r\n")||
               send(pair->server,frame.data(),frame.size(),MSG_NOSIGNAL)!=static_cast<ssize_t>(frame.size())||
               shutdown(pair->server,SHUT_WR)!=0)::thm::qualification::test_diagnostic::abort_at();
            // Drain data, then exercise the actual EOF/parse/take/notify turn.
            for(unsigned i=0;i<100;++i){
                if(!pair->readable(fd))::thm::qualification::test_diagnostic::abort_at();
                char c{};
                const auto peek=recv(fd,&c,1,MSG_PEEK|MSG_DONTWAIT);
                if(peek==0)break;
                if(peek<0||printer.step_http()!=PrinterHttpProgress::pending)::thm::qualification::test_diagnostic::abort_at();
            }
            char c{};
            if(recv(fd,&c,1,MSG_PEEK|MSG_DONTWAIT)!=0)::thm::qualification::test_diagnostic::abort_at();
            probe.reads=0;probe.delay_at=late?completion_reads:0;
            delivered=printer.step_http()==PrinterHttpProgress::delivered;
        }else{
            probe.reads=0;probe.delay_at=late?completion_reads:0;
            delivered=printer.submit(token,{reinterpret_cast<const std::uint8_t*>(frame.data()),frame.size()},duration);
        }
        check(delivered==!late&&probe.reads==completion_reads&&(!late||probe.expired)&&
              (!http||closed_fd(fd)),
              "completed notification must still fit the operation budget");
        const auto report=printer.view();
        const auto after=platform_monotonic_tick();
        check(after&&addressed_identity(wifi.current(after),after)==id&&
              (late?(!report.network&&!printer.begin(id,2,1000000)):
                  (report.network==id&&report.observation.progress_permille&&
                   report.observation.progress_permille->value==500&&report.revisions.activity==1)),
              "late publication retires only its provider; timely publication remains available");
    }
    // Fail only the fourth borrowed-network observation (the nested
    // fragment check, after start and the outer fragment check succeeded).
    // The selected provider must retire without invalidating the shared
    // network owner with a synthetic missing clock.
    {
        NetworkStatusOwner wifi(10000000);
        struct Probe {NetworkStatusOwner* network;unsigned reads{},fail_at{},missing_ticks{};};
        Probe probe{&wifi};
        NetworkStatusPort borrowed{&probe,[](void* p,std::optional<NetworkTick> tick) noexcept {
            auto& x=*static_cast<Probe*>(p);
            if(!tick)++x.missing_ticks;
            if(++x.reads==x.fail_at)return std::optional<NetworkStatus>{};
            return x.network->current(tick);
        }};
        CandidateApplication app({{11,22,{1,2,3},10,2},7,100,200},{2,1,100,5},10000000,1);
        const pa::AdvisoryConfig config{{P::prusa,11,22},true,true,false,10000000,0,0};
        const auto now=platform_monotonic_tick();
        if(!now)::thm::qualification::test_diagnostic::abort_at();
        constexpr NetworkIdentity id{1,1};
        check(wifi.submit({id,1,*now,LinkPhase::addressed},now)&&
              app.select_printer(borrowed,config)&&app.begin_printer(id,1,5000000),
              "shared network isolation setup");
        constexpr std::string_view body=R"({"printer":{"state":"PRINTING"},"job":{"progress":50}})";
        const auto frame=std::string("HTTP/1.1 200 OK\r\nContent-Length: ")+std::to_string(body.size())+
            "\r\nContent-Type: application/json\r\n\r\n"+std::string(body);
        probe.reads=0;probe.fail_at=4;
        check(!app.submit_printer({TransportLane::http,id,1,1},
              {reinterpret_cast<std::uint8_t const*>(frame.data()),frame.size()},1000000)&&
              probe.reads==4&&probe.missing_ticks==0,
              "unconfirmed provider frame retires only its own session");
        // Use one exact tick for the positive shared-network observation.
        const auto after=platform_monotonic_tick();
        check(after&&addressed_identity(wifi.current(after),after)==id&&
              !app.printer_view().network&&!app.begin_printer(id,2,1000000),
              "shared network remains usable after terminal printer retirement");
    }
}
// Shared preflight gate plus the existing native queue and trial driver.
// No SDK registry, real credentials or radio operation in this fixture.
void station_trial_preflight_tests(){
    using namespace thm::qualification;
    struct Fixture {
        StationEventQueue events{100};
        unsigned prepares{},resolves{},arms{},starts{},disconnects{},drains{};
        bool allow{true};
        StationLifecycleWitness lifecycle() noexcept {
            return {this,[](void* p,WifiSetupRequest const&) noexcept {
                auto& f=*static_cast<Fixture*>(p);++f.prepares;return f.allow;
            },[](void* p,WifiSetupRequest const&) noexcept {
                ++static_cast<Fixture*>(p)->drains;return true;
            }};
        }
        StationCredentialSource credentials() noexcept {
            return {this,[](void* p,std::uint64_t,StationCredentials& c) noexcept {
                ++static_cast<Fixture*>(p)->resolves;
                c.ssid[0]='T';c.ssid_size=1;c.password_size=8;
                std::fill_n(c.password.begin(),c.password_size,static_cast<std::uint8_t>('x'));
                return true;
            }};
        }
        StationRadioPort radio() noexcept {
            return {this,[](void* p,StationCredentials const&,NetworkTick,NetworkTick) noexcept {
                ++static_cast<Fixture*>(p)->starts;return true;
            },[](void* p) noexcept {
                ++static_cast<Fixture*>(p)->disconnects;return true;
            }};
        }
        StationTrialWitness witness() noexcept {
            return {this,[](void* p,WifiSetupRequest const& r) noexcept {
                auto& f=*static_cast<Fixture*>(p);
                return f.lifecycle().prepare_trial(f.events.first_start(),r);
            },[](void*) noexcept{return std::optional<WifiTrialEvidence>{};},
            [](void* p,WifiSetupRequest const& r) noexcept {
                auto& f=*static_cast<Fixture*>(p);
                return f.lifecycle().quiescent(p,r);
            },[](void* p,WifiSetupRequest const& r,std::span<std::uint8_t const> ssid,NetworkTick now) noexcept {
                auto& f=*static_cast<Fixture*>(p);++f.arms;
                return f.events.arm_trial(r,ssid,now);
            }};
        }
    };
    for(unsigned kind=0;kind<6;++kind){
        Fixture f;bool setup=true;
        // No start; queued but unconsumed; consumed zero-tick start;
        // retired stream; subsequent activity; lifecycle provider refusal.
        if(kind!=0)setup=f.events.enqueue(StationEvent::started,0);
        if(kind>=2)(void)f.events.port().current(0);
        if(kind==3)setup=setup&&!f.events.enqueue(StationEvent::stream_lost,{});
        if(kind==4){
            setup=setup&&f.events.enqueue(StationEvent::disconnected,1);
            (void)f.events.port().current(1);
        }
        f.allow=kind!=5;
        StationTrialDriver driver(f.credentials(),f.radio(),f.witness(),&f,
            [](void*) noexcept{return std::optional<NetworkTick>{10};});
        const auto port=driver.port();const WifiSetupRequest r{1,1,20,20};
        const bool admitted=kind==2;
        check(setup&&port.stage(port.context,r)==admitted&&
              f.prepares==(admitted?2U:kind==5?1U:0U)&&
              f.resolves==(admitted?1U:0U)&&f.arms==(admitted?1U:0U)&&
              f.starts==(admitted?1U:0U),
              "consumed first-start and lifecycle preflight before credential resolution");
        check(port.abort(port.context,r)&&f.disconnects==(admitted?1U:0U)&&
              f.drains==(admitted?1U:0U)&&!port.abort(port.context,r)&&!port.stage(port.context,r),
              "preflight refusal never disconnects or rearms; successful fixture cleans once");
    }
}
#endif
#include "web_worker_channel_tests.hpp"
#include "web_tcp_worker_checks.hpp"
void web_tcp_worker_cutoff_tests(){
    using namespace thm::qualification;
    using namespace thm::qualification::web_worker_test;
    using namespace thm::qualification::native_test;
    const auto prior_failed=failed;
    for(unsigned stopped=0;stopped<2;++stopped){
        WebWorkerChannel channel;
        SocketBoundaryProbe probe{SocketBoundary::worker_transmit,-1,0,true};
        std::atomic<bool> inject{false},armed{false};
        // All backend lifetime and calls belong to this worker thread.
        std::thread delayed([&]{
            WebTcpWorker worker(channel);
            for(;;){
                if(inject.load(std::memory_order_acquire)){
                    SocketBoundaryScope boundary(probe);
                    armed.store(true,std::memory_order_release);
                    if(worker.turn())break;
                }else if(worker.turn())break;
                std::this_thread::yield();
            }
        });
        const auto wait=[&](std::uint64_t id,std::uint64_t tick){
            const auto limit=now()+3000000;
            WebWorkerObservation r{};
            for(;;){
                if(channel.take(id,tick,r))return r;
                if(now()>=limit)::thm::qualification::test_diagnostic::abort_at();
                std::this_thread::yield();
            }
        };
        auto start=now();auto ticket=channel.submit(WebWorkerOp::open,0,start,start+3000000);
        if(!ticket)::thm::qualification::test_diagnostic::abort_at();
        auto opened=wait(*ticket,start);
        if(!opened.current||!opened.result.port)::thm::qualification::test_diagnostic::abort_at();
        int fd=connect_peer(opened.result.port);
        start=now();ticket=channel.submit(WebWorkerOp::accept,0,start,start+3000000);
        if(!ticket)::thm::qualification::test_diagnostic::abort_at();
        auto accepted=wait(*ticket,start);
        if(!accepted.current||!accepted.result.scope)::thm::qualification::test_diagnostic::abort_at();
        start=now();const auto cutoff=start+1000000;
        probe.deadline=cutoff;
        inject.store(true,std::memory_order_release);
        while(!armed.load(std::memory_order_acquire)){if(now()>=cutoff)::thm::qualification::test_diagnostic::abort_at();std::this_thread::yield();}
        const std::array<std::uint8_t,1> data{0x42};
        ticket=channel.submit(WebWorkerOp::write,accepted.result.scope,start,cutoff,1,data);
        if(!ticket)::thm::qualification::test_diagnostic::abort_at();
        std::uint8_t byte{};
        const bool actual=readable(fd)&&recv(fd,&byte,1,MSG_DONTWAIT)==1&&byte==data[0];
        WebWorkerObservation early{};
        const bool pending=!channel.take(*ticket,start,early);
        if(stopped)channel.request_stop();
        check(actual&&pending&&(!stopped||channel.stop_state()==WebWorkerStop::requested),
              "actual worker wire side effect while owner continues and STOP never waits");
        bool autonomous=true;
        if(!stopped){
            const auto terminal_limit=now()+3000000;
            while(channel.stop_state()==WebWorkerStop::running){
                if(now()>=terminal_limit)::thm::qualification::test_diagnostic::abort_at();
                std::this_thread::yield();
            }
            autonomous=channel.stop_state()==WebWorkerStop::released&&channel.completion_ready(*ticket);
        }
        const auto observed=pending?wait(*ticket,start):early;
        const auto limit=now()+3000000;
        while(channel.stop_state()==WebWorkerStop::requested){if(now()>=limit)::thm::qualification::test_diagnostic::abort_at();std::this_thread::yield();}
        delayed.join();
        check(autonomous&&!observed.current&&observed.result.outcome==WebWorkerOutcome::accepted&&
              observed.result.size==1&&probe.calls==1&&probe.result==1&&probe.after&&*probe.after>=cutoff,
              "worker-side post-send deadline refuses stale success while retaining accepted bytes");
        check(channel.stop_state()==WebWorkerStop::released&&eof(fd)&&
              !channel.submit(WebWorkerOp::open,0,now(),now()+3000000),
              "late/STOP worker release confirmed separately, no domain reuse");
        (void)close(fd);
    }
    std::printf("THERMION_WEB_TCP_WORKER_DEFERRED_SEND %s\n",failed==prior_failed?"2/2":"FAILED");
}
#include "web_async_preview_tests.hpp"
void selected_boot_heap_elapsed_tests(){
    using namespace thm::qualification;
    SelectedBootHeapElapsed elapsed{};
    const auto accept=[&](std::uint64_t a,std::uint64_t b,std::uint64_t c,std::uint64_t d,
                          unsigned x,unsigned y,unsigned total) {
        return selected_boot_heap_elapsed(a,b,c,d,elapsed)&&
            elapsed.internal_us==x&&elapsed.dma_us==y&&elapsed.pair_us==total;
    };
    const auto refuse=[&](std::uint64_t a,std::uint64_t b,std::uint64_t c,std::uint64_t d) {
        elapsed={1,2,3};
        return !selected_boot_heap_elapsed(a,b,c,d,elapsed)&&
            elapsed.internal_us==0&&elapsed.dma_us==0&&elapsed.pair_us==0;
    };
    check(accept(5,5,5,5,0,0,0),"zero-duration sampled pair remains representable");
    check(accept(100,200,300,10100,100,9800,10000),"exact whole pair budget preserves actual intervals");
    check(accept(1,4,6,9,3,3,8),"inter-query delay charged against pair, not individual durations");
    check(accept(1,5001,5001,10001,5000,5000,10000),"adjacent queries at exact budget");
    check(refuse(2,1,3,4),"internal clock reversal clears entire result");
    check(refuse(1,3,2,4),"overlapping observations are refused");
    check(refuse(1,2,4,3),"DMA clock reversal clears entire result");
    check(refuse(0,1,10000,10001),"inter-query delay over budget is refused");
    constexpr auto max=std::numeric_limits<std::uint64_t>::max();
    check(accept(max-10000,max-5000,max-4000,max,5000,4000,10000),"absolute wide clock near limit retains bounded differences");
    check(refuse(0,1,2,max),"wide overflow-sized duration is refused before narrowing");
}
int main(){
std::setvbuf(stdout,nullptr,_IOLBF,0);
const auto panel_before=n,panel_failed=failed;
thm::qualification::local_panel_test::run([](bool ok,char const* message){check(ok,message);});
std::printf("THERMION_SELECTED_LOCAL_PANEL_CHECKS %u/%u\n",n-panel_before-(failed-panel_failed),n-panel_before);
const auto application_before=n,application_failed=failed;
thm::qualification::application_test::run([](bool ok,char const* message){check(ok,message);});
std::printf("THERMION_SELECTED_APPLICATION_CHECKS %u/%u\n",n-application_before-(failed-application_failed),n-application_before);
const auto connectivity_before=n,connectivity_failed=failed;
thm::qualification::connectivity_test::run([](bool ok,char const* message){check(ok,message);});
std::printf("THERMION_SELECTED_CONNECTIVITY_CHECKS %u/%u\n",n-connectivity_before-(failed-connectivity_failed),n-connectivity_before);
const auto duration_before=n,duration_failed=failed;
selected_boot_heap_elapsed_tests();
std::printf("THERMION_SELECTED_HEAP_ELAPSED %u/%u\n",n-duration_before-(failed-duration_failed),n-duration_before);
const auto async_before=n,async_failed=failed;
thm::qualification::async_preview_tests([](bool ok,char const* message){check(ok,message);});
std::printf("THERMION_WEB_ASYNC_PREVIEW %u/%u\n",n-async_before-(failed-async_failed),n-async_before);
web_worker_channel_tests([](bool ok,char const* message){check(ok,message);});
const auto worker_before=n,worker_failed=failed;
thm::qualification::web_worker_test::serial([](bool ok,char const* message){check(ok,message);});
thm::qualification::web_worker_test::threaded([](bool ok,char const* message){check(ok,message);});
thm::qualification::web_worker_test::stop_race([](bool ok,char const* message){check(ok,message);});
web_tcp_worker_cutoff_tests();
std::printf("THERMION_WEB_TCP_WORKER_NATIVE %u/%u\n",n-worker_before-(failed-worker_failed),n-worker_before);
#ifdef THERMION_TEST_NVS
passive_printer_field_age_tests();application_printer_tests();application_printer_http_tests();application_image_inspection_tests();application_nvs_local_tests();application_wifi_setup_tests();wifi_device_key_tests();printer_trust_profile_tests();bound_sealed_wifi_writer_tests();sealed_wifi_writer_tests();application_nvs_wifi_tests();station_credential_slot_tests();station_trial_driver_tests();station_trial_preflight_tests();ota_layout_policy_tests();ota_target_binding_tests();boot_hardware_consistency_tests();boot_observation_binding_tests();manifest_writer_tests();selection_journal_tests();retired_journal_stage_tests();boot_byte_readback_tests();
#endif
peer_provision_tests();platform_entropy_tests();check(exchange_fixture()==0,"same target fixture");exercise();credential_binding();owned_lifetime();listener_lifecycle();listener_credential_lifetime();response_parser();signed_reply_tests();signed_server_tests();challenge_wire_tests();client_lifecycle();challenge_tcp_tests();challenge_server_cutoff_tests();challenge_client_cutoff_tests();challenge_client_reply_cutoff_tests();challenge_server_handoff_cutoff_tests();challenge_client_connect_cutoff_tests();challenge_transport_pending_cutoff_tests();challenge_transport_send_cutoff_tests();challenge_transport_close_cutoff_tests();challenge_listener_accept_cutoff_tests();challenge_listener_open_cutoff_tests();challenge_listener_admission_cutoff_tests();challenge_listener_tests();std::printf("THERMION_SIGNED_EXCHANGE_CHECKS %u/%u\n",n-failed,n);return failed?1:0;}
