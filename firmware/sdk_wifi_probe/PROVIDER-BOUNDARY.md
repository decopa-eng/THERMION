# Wi-Fi SDK callback provider boundary — Rev01

Input: `9358d8e5021ce34d4e6340e3b7c4399aa064571f`. Original implementation and same-agent technical review; no independent acceptance. The SDK collector is not yet a Wi-Fi provider that can publish readiness.

## Pinned SDK findings

- [esp_event.c, lines 678–760](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_event/esp_event.c#L678-L760): the loop dequeues an event, acquires the recursive mutex and dispatches it using the handler registry at dispatch time. A newly registered handler may therefore see an event queued before registration. The registration context is not a producer generation.
- [esp_event.c, lines 955–998](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_event/esp_event.c#L955-L998): unregistering from another task serializes handler removal with the loop mutex; in-handler removal has a deferred cleanup path. Handler removal is not a proof of all producer work stopped or queued events drained.
- [esp_event.c, lines 788–850](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_event/esp_event.c#L788-L850): deleting an event loop handles in-flight posts and discards queued records. This is not permission to delete the shared default system loop; other consumers and producers must be considered.
- [esp_wifi_types_generic.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/include/esp_wifi_types_generic.h): STA association/disconnection payloads do not carry a THERMION attempt token. [esp_netif_types.h](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_netif/include/esp_netif_types.h) identifies the netif and IPv4 tuple for GOT_IP but not the application attempt; ip_changed alone cannot distinguish first acquisition from renewal.
- [wifi_default.c, lines 327–350 and 464–470](https://github.com/espressif/esp-idf/blob/051e4c4eb20346e043cdd47bc388fde75ff8af63/components/esp_wifi/src/wifi_default.c#L327-L350): default-handler/netif ownership has shared state. Do not destroy an unowned netif or assume default-handler removal drains the loop.

## Binding gates

| Gate | Required evidence |
|---|---|
| Context lifetime | Stable nonmoving collector and expected netif; exact successful handler removal and callback quiescence before destruction; no reuse on uncertainty. |
| Producer attribution | Stop all relevant producers and establish an ordered drain boundary before a new attempt; a handler instance pointer, current attempt counter or netif pointer alone is insufficient. |
| Loss visibility | Local mailbox overflow/retirement is sticky; upstream event-loop posting failures, omitted loss events and scheduling delays need separate fail-closed supervision. |
| Readiness | Serialized consumer must validate current generation, association, netif, IP tuple and freshness. A returned raw notice is historical, not authority. IP change/loss and ambiguous attribution retire current dependent sessions. |
| Work bounds | Fixed four-record collector; one consumer, short critical sections, no waits in callback body; measure interrupt masking, event/task latency, peak stack/heap and RF behavior on target before runtime acceptance. |
| Teardown failure | Keep resource/context retired but alive if unregister, stop or drain evidence is missing; never rearm or automatically declare success. Shared default loop deletion is not an assumed solution. |

No SDK callback registration, radio start, transport, product link or execution is included in Rev27. Do not connect raw notices to MockWifiIngress by inventing a generation. The next implementation should establish an explicit producer/owner lifetime contract and test adversarial interleavings before enabling any real provider. No product tasks closed.

Rev28 adds one-shot Wi-Fi/IP handler registration ownership witness: two exact instance handles, reverse rollback, retire collector before removal, no retries after contradictory receipts or failed unregister, quarantine uncertain handles. Closed is only registration disposition, never proof of producer cessation, queue drain, readiness, or safe context destruction. 80 synthetic outcome combinations crossed with removal outcomes, no executed SDK registration; new SDK adapter imports only exact instance register/unregister lifecycle APIs; separate C3 compile-only experiment now includes collector, registration and ABI probe. Externally owned default loop/netif, one serialized control task outside callbacks, no driver calls or rearm. Pinned esp_event.c 856–998 supports the API boundary; upstream event loss, producer stop/drain, real concurrency and runtime remain open. CI pending. No product admission or physical operation.
