#include "sodium_verifier.hpp"
#include <cstdio>
using namespace thm::candidate;
using thm::qualification::SodiumVerifier;
namespace {
constexpr AuthKey key{0xd7,0x5a,0x98,0x01,0x82,0xb1,0x0a,0xb7,0xd5,0x4b,0xfe,0xd3,0xc9,0x64,0x07,0x3a,0x0e,0xe1,0x72,0xf3,0xda,0xa6,0x23,0x25,0xaf,0x02,0x1a,0x68,0xf7,0x07,0x51,0x1a};
constexpr AuthSignature rfc{0xe5,0x56,0x43,0x00,0xc3,0x60,0xac,0x72,0x90,0x86,0xe2,0xcc,0x80,0x6e,0x82,0x8a,0x84,0x87,0x7f,0x1e,0xb8,0xe5,0xd9,0x74,0xd8,0x73,0xe0,0x65,0x22,0x49,0x01,0x55,0x5f,0xb8,0x82,0x15,0x90,0xa3,0x3b,0xac,0xc6,0x1e,0x39,0x70,0x1c,0xf9,0xb4,0x6b,0xd2,0x5b,0xf5,0xf0,0x59,0x5b,0xbe,0x24,0x65,0x51,0x41,0x43,0x8e,0x7a,0x10,0x0b};
constexpr AuthSignature app{0x70,0x39,0x09,0xa4,0x05,0x60,0xf4,0xdf,0x53,0x75,0xdc,0x89,0xd2,0xdd,0x44,0x6b,0x13,0x89,0x5e,0xbf,0x6a,0xee,0x38,0x62,0xb4,0xad,0x1b,0x3e,0x9d,0x69,0x05,0x11,0x10,0x76,0xe6,0xfc,0xa9,0x6c,0x27,0x7a,0x5c,0xa5,0xf1,0xbf,0x02,0x4d,0x39,0x95,0xb1,0xba,0xff,0x6a,0x76,0x87,0xfa,0xd2,0xda,0x0b,0x08,0x3e,0x85,0xe6,0xa3,0x05};
constexpr AuthEpoch epoch{1,2,3};
constexpr SessionToken token{TransportLane::http,{1,1},1,1};
constexpr ApiCredential credential{1,key,epoch,{1,1},TransportLane::http,1,10,true,true};
constexpr SignedApiProof proof{1,epoch,{token,ApiOperation::status,0,5},app};
unsigned n{},failed{};
void check(bool ok,char const* label){++n;if(!ok){++failed;std::fprintf(stderr,"FAIL %s\n",label);}}
}
int candidate_sodium_vectors() noexcept {
    n=failed=0;SodiumVerifier verifier;
    check(verifier.ready(),"initialization");
    check(verifier.verify(key,{},rfc),"RFC8032 empty vector");
    check(verifier.verify_proof(credential,proof),"THERMION canonical 106-byte vector");
    const auto bytes=encode_auth(proof);
    check(verifier.verify(key,bytes,app),"canonical detached vector");
    for(std::size_t i=0;i<app.size();++i){
        auto bad=app;bad[i]^=1;
        check(!verifier.verify(key,bytes,bad),"signature corruption");
    }
    for(std::size_t i=0;i<bytes.size();++i){
        auto bad=bytes;bad[i]^=1;
        check(!verifier.verify(key,bad,app),"message corruption");
    }
    for(std::size_t i=0;i<key.size();++i){
        auto bad=key;bad[i]^=1;
        check(!verifier.verify(bad,bytes,app),"key corruption");
    }
    check(!verifier.verify({},bytes,app),"zero public key");
    AuthKey identity{};identity[0]=1;
    check(!verifier.verify(identity,bytes,app),"small-order identity");
    auto bad=app;for(std::size_t i=32;i<64;++i)bad[i]=0xff;
    check(!verifier.verify(key,bytes,bad),"noncanonical scalar");
    auto changed=proof;changed.generation=2;
    check(!verifier.verify_proof(credential,changed),"generation mismatch");
    changed=proof;changed.epoch[0]^=1;
    check(!verifier.verify_proof(credential,changed),"epoch mismatch");
    changed=proof;changed.request.token.operation=2;
    check(!verifier.verify_proof(credential,changed),"operation binding");
    changed=proof;changed.request.token.lane=TransportLane::mqtt;
    check(!verifier.verify_proof(credential,changed),"lane binding");
    changed=proof;changed.request.operation=ApiOperation::stop;
    check(!verifier.verify_proof(credential,changed),"operation class binding");
    std::printf("THERMION_SODIUM_VECTOR_CHECKS %u/%u\n",n-failed,n);
    return failed?1:0;
}
