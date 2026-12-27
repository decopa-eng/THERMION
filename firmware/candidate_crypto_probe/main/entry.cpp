#include <psa/crypto.h>
#include <array>
#include <cstdint>
#include <cstdio>
// Public RFC 8032 Ed25519 test 1 (empty message). No private material.
// This specimen is link-only; no runtime result is claimed in CI.
namespace {
constexpr std::array<std::uint8_t,32> public_key{0xd7,0x5a,0x98,0x01,0x82,0xb1,0x0a,0xb7,0xd5,0x4b,0xfe,0xd3,0xc9,0x64,0x07,0x3a,0x0e,0xe1,0x72,0xf3,0xda,0xa6,0x23,0x25,0xaf,0x02,0x1a,0x68,0xf7,0x07,0x51,0x1a};
constexpr std::array<std::uint8_t,64> signature{0xe5,0x56,0x43,0x00,0xc3,0x60,0xac,0x72,0x90,0x86,0xe2,0xcc,0x80,0x6e,0x82,0x8a,0x84,0x87,0x7f,0x1e,0xb8,0xe5,0xd9,0x74,0xd8,0x73,0xe0,0x65,0x22,0x49,0x01,0x55,0x5f,0xb8,0x82,0x15,0x90,0xa3,0x3b,0xac,0xc6,0x1e,0x39,0x70,0x1c,0xf9,0xb4,0x6b,0xd2,0x5b,0xf5,0xf0,0x59,0x5b,0xbe,0x24,0x65,0x51,0x41,0x43,0x8e,0x7a,0x10,0x0b};
}
extern "C" void app_main() {
    // NOT an authentication provider. No flash or execution authorization.
    auto init=psa_crypto_init();
    psa_key_attributes_t attr=PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&attr,PSA_KEY_TYPE_ECC_PUBLIC_KEY(PSA_ECC_FAMILY_TWISTED_EDWARDS));
    psa_set_key_bits(&attr,255);
    psa_set_key_usage_flags(&attr,PSA_KEY_USAGE_VERIFY_MESSAGE);
    psa_set_key_algorithm(&attr,PSA_ALG_PURE_EDDSA);
    psa_key_id_t key{};
    auto imported=init==PSA_SUCCESS?psa_import_key(&attr,public_key.data(),public_key.size(),&key):init;
    psa_reset_key_attributes(&attr);
    std::uint8_t empty{};
    auto verified=imported==PSA_SUCCESS?psa_verify_message(key,PSA_ALG_PURE_EDDSA,&empty,0,signature.data(),signature.size()):imported;
    auto bad=signature;bad[0]^=1;
    auto rejected=imported==PSA_SUCCESS?psa_verify_message(key,PSA_ALG_PURE_EDDSA,&empty,0,bad.data(),bad.size()):imported;
    auto destroyed=imported==PSA_SUCCESS?psa_destroy_key(key):imported;
    std::printf("PSA_ED25519_RUNTIME_NOT_ADMITTED init=%ld import=%ld verify=%ld bad=%ld destroy=%ld\n",
      static_cast<long>(init),static_cast<long>(imported),static_cast<long>(verified),static_cast<long>(rejected),static_cast<long>(destroyed));
}
