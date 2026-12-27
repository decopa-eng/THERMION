#pragma once
#include "challenge_client.hpp"
#include "signed_reply_server.hpp"
#include "owned_loopback_exchange.hpp"
namespace thm::qualification {
enum class ChallengeTcpProgress : std::uint8_t { pending, sent, verified, refused, io_failed };
struct ChallengeTcpResult {
    ChallengeTcpProgress progress{ChallengeTcpProgress::refused};
    std::optional<VerifiedReplyClaim> claim{};
};
// Local TCP qualification, one socket at a time. The selected protocol
// owner must outlive this adapter and may not be driven elsewhere while
// active. Each accepted descriptor transfers exclusive ownership.
// Caller supplies the independently reserved server token and monotonic
// local ticks. No discovery, TLS, legacy protocol fallback or physical I/O.
class ChallengeTcp final {
    ChallengeClient* client_{};
    SignedReplyServer* server_{};
    OwnedStream stream_{};
    std::array<std::uint8_t,260> input_{};
    std::size_t used_{};
    candidate::SessionToken token_{};
    candidate::NetworkTick deadline_{};
    std::optional<candidate::NetworkTick> last_{};
    bool busy_{},retired_{};
    void close_stream(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool clock(std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool take(OwnedStream&&) noexcept;
public:
    explicit ChallengeTcp(ChallengeClient& client) noexcept:client_(&client){}
    explicit ChallengeTcp(SignedReplyServer& server) noexcept:server_(&server){}
    ~ChallengeTcp();
    ChallengeTcp(ChallengeTcp const&)=delete;
    ChallengeTcp& operator=(ChallengeTcp const&)=delete;
    [[nodiscard]] bool begin_client(OwnedStream&&,candidate::ApiRequest,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] bool begin_server(OwnedStream&&,candidate::SessionToken,candidate::NetworkTick deadline,
        std::optional<candidate::NetworkTick>) noexcept;
    [[nodiscard]] ChallengeTcpResult step(std::optional<candidate::NetworkTick>) noexcept;
    void cancel(std::optional<candidate::NetworkTick>) noexcept;
};
}
