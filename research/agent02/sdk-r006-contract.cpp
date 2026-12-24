// THERMION Ajan 02 R006. Original research-only model; no hardware/SDK calls.
#include <array>
#include <cstdint>
#include <cstdio>
#include <expected>
#include <type_traits>
#include <utility>

static_assert(__cplusplus == 202302L, "exact C++23 required");
static_assert(sizeof(std::uint32_t) == 4);
struct Gpio { std::uint8_t value; };
struct Pad { std::uint8_t value; };
static_assert(!std::is_convertible_v<Gpio, Pad>);
enum class Error : std::uint8_t { unavailable, invalid };
constexpr std::expected<Pad, Error> pad_for(Gpio g) noexcept {
    constexpr std::array<unsigned, 22> pads{12,13,5,6,18,19,20,21,22,23,16,0,0,0,0,0,0,0,26,27,30,31};
    if (g.value >= pads.size()) return std::unexpected(Error::invalid);
    const auto p = pads[g.value];
    if (p == 0) return std::unexpected(Error::unavailable);
    return Pad{static_cast<std::uint8_t>(p)};
}
static_assert(pad_for(Gpio{18})->value == 26);
static_assert(!pad_for(Gpio{11}).has_value());
// An abstract record only; never a wire/NVS format or actuator command.
struct Evidence { bool identified, valid, current, matching_epoch, durable, fault_free; };
constexpr bool accepted(Evidence e) noexcept {
    return e.identified && e.valid && e.current && e.matching_epoch && e.durable && e.fault_free;
}
constexpr bool elapsed_within(std::uint32_t now, std::uint32_t then, std::uint32_t bound) noexcept {
    // Caller must establish same epoch and a maximum observation interval shorter than wrap.
    return static_cast<std::uint32_t>(now - then) <= bound;
}
static_assert(elapsed_within(0, UINT32_MAX, 1));
static_assert(!elapsed_within(0, UINT32_MAX - 1, 1));
enum class Event : std::uint8_t { verified, dirty, commit_ok, commit_fail, fault, reset, clear, remap };
struct Model { bool verified{}, dirty{}, durable{}, fault{}; };
constexpr Model transition(Model m, Event e) noexcept {
    switch (e) {
    case Event::verified: m.verified = true; break;
    case Event::dirty: m.dirty = true; m.durable = false; break;
    case Event::commit_ok: if (m.dirty && m.verified && !m.fault) { m.durable = true; m.dirty = false; } break;
    case Event::commit_fail: m.durable = false; m.dirty = true; break;
    case Event::fault: m.fault = true; m.durable = false; break;
    case Event::reset: m.verified = false; m.durable = false; break;
    case Event::clear: m.fault = false; m.verified = false; m.durable = false; break;
    case Event::remap: m.verified = false; m.durable = false; m.dirty = true; break;
    }
    return m;
}
constexpr bool eligible(Model m) noexcept { return m.verified && m.durable && !m.dirty && !m.fault; }
extern "C" int thm_r006_probe(unsigned bits) noexcept {
    const auto bit = [bits](unsigned n){ return (bits & (1u << n)) != 0u; };
    return accepted({bit(0),bit(1),bit(2),bit(3),bit(4),bit(5)}) ? 1 : 0;
}
#ifndef THM_OBJECT_ONLY
int main() {
    unsigned pads = 0, unavailable = 0, invalid = 0;
    for (unsigned i=0; i<256; ++i) {
        auto p = pad_for(Gpio{static_cast<std::uint8_t>(i)});
        if (p) ++pads; else if (p.error()==Error::unavailable) ++unavailable; else ++invalid;
    }
    if (pads!=15 || unavailable!=7 || invalid!=234) return 1;
    unsigned admits=0;
    for(unsigned i=0;i<64;++i) admits+=static_cast<unsigned>(thm_r006_probe(i));
    if (admits!=1) return 2;
    unsigned sequences=0, steps=0, eligible_final=0;
    for(unsigned k=0;k<32768;++k) {
        Model m{}; unsigned word=k;
        for(unsigned i=0;i<5;++i) {
            const auto ev=static_cast<Event>(word%8u); word/=8u;
            m=transition(m,ev); ++steps;
            if ((ev==Event::dirty||ev==Event::commit_fail||ev==Event::fault||ev==Event::reset||ev==Event::clear||ev==Event::remap)&&eligible(m)) return 3;
            if (m.fault&&eligible(m)) return 4;
        }
        ++sequences; eligible_final+=eligible(m)?1u:0u;
    }
    if (sequences!=32768||steps!=163840||eligible_final==0) return 5;
    std::printf("PASS pads=%u unavailable=%u invalid=%u predicates=64 admitted=%u sequences=%u steps=%u eligible_final=%u cplusplus=%ld\n",pads,unavailable,invalid,admits,sequences,steps,eligible_final,static_cast<long>(__cplusplus));
}
#endif
