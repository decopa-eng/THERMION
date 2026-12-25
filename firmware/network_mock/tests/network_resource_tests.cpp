#include "thm/mock_wifi.hpp"
#include "thm/mock_http_session.hpp"
#include "thm/mock_http_request.hpp"
#include "thm/mock_mqtt.hpp"
#include "thm/mock_websocket.hpp"
#include "thm/mock_tls_policy.hpp"
#include "thm/mock_auth.hpp"
#include "thm/mock_ingress.hpp"
#include <cstdio>
using namespace thm;
int main(){
    // Actual ABI object sizes; no target RAM or runtime stack inference.
    std::printf("THERMION_NETWORK_OBJECT_BYTES {\"wifi\":%zu,\"http_session\":%zu,\"http_request\":%zu,\"mqtt\":%zu,\"websocket\":%zu,\"tls\":%zu,\"auth\":%zu,\"sum\":%zu}\n",
        sizeof(MockWifi),sizeof(MockHttpSession),sizeof(MockHttpRequest),sizeof(MockMqtt),
        sizeof(MockWebSocket),sizeof(MockTlsPolicy),sizeof(MockAuth),
        sizeof(MockWifi)+sizeof(MockHttpSession)+sizeof(MockHttpRequest)+sizeof(MockMqtt)+
        sizeof(MockWebSocket)+sizeof(MockTlsPolicy)+sizeof(MockAuth));
    // Force real strong references to every fixture owner in this executable.
    MockWifi wifi({});MockHttpSession http({});MockHttpRequest req({});
    MockMqtt mqtt({});MockWebSocket ws({});MockTlsPolicy tls({});MockAuth auth({});
    bool const ok=wifi.start(0)==LinkResult::rejected&&
        http.begin(std::nullopt,0)==HttpResult::unavailable&&
        req.begin({},0)==RequestResult::unavailable&&
        mqtt.begin(std::nullopt,0)==MqttResult::unavailable&&
        ws.begin(std::nullopt,0)==WsResult::unavailable&&
        !tls.begin({},std::nullopt,0)&&
        validate_mock_ingress({}, {},0,0,std::nullopt,auth.port(),0).status==IngressStatus::malformed;
    std::printf("THERMION_NETWORK_RESOURCE_CHECKS %u/1\n",ok?1U:0U);
    return ok?0:1;
}
