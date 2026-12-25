// Type-only SDK witness. No app_main, API calls, data objects or runtime.
#include <esp_http_server.h>
#include <cstddef>
#include <type_traits>
#include "web_sdk_result.hpp"

using RawSend = int (*)(httpd_req_t*,char const*,std::size_t);
using RequestFd = int (*)(httpd_req_t*);
using TriggerClose = esp_err_t (*)(httpd_handle_t,int);
using SendCallback = int (*)(httpd_handle_t,int,char const*,std::size_t,int);
using SendOverride = esp_err_t (*)(httpd_handle_t,int,httpd_send_func_t);
static_assert(std::is_same_v<decltype(&httpd_send),RawSend>);
static_assert(std::is_same_v<decltype(&httpd_req_to_sockfd),RequestFd>);
static_assert(std::is_same_v<decltype(&httpd_sess_trigger_close),TriggerClose>);
static_assert(std::is_same_v<httpd_send_func_t,SendCallback>);
static_assert(std::is_same_v<decltype(&httpd_sess_set_send_override),SendOverride>);
static_assert(HTTPD_SOCK_ERR_INVALID<0&&HTTPD_SOCK_ERR_TIMEOUT<0&&HTTPD_SOCK_ERR_FAIL<0);
static_assert(HTTPD_SOCK_ERR_INVALID!=HTTPD_SOCK_ERR_TIMEOUT&&
              HTTPD_SOCK_ERR_INVALID!=HTTPD_SOCK_ERR_FAIL&&
              HTTPD_SOCK_ERR_TIMEOUT!=HTTPD_SOCK_ERR_FAIL);
static_assert(sizeof(void*)==4&&sizeof(std::size_t)==4);

static_assert(ESP_OK==0);
static_assert(thm::classify_httpd_send(HTTPD_SOCK_ERR_INVALID,512).outcome==thm::WebRawOutcome::uncertain&&
              thm::classify_httpd_send(HTTPD_SOCK_ERR_TIMEOUT,512).outcome==thm::WebRawOutcome::uncertain&&
              thm::classify_httpd_send(HTTPD_SOCK_ERR_FAIL,512).outcome==thm::WebRawOutcome::uncertain);
static_assert(thm::classify_httpd_send(0,512).outcome==thm::WebRawOutcome::uncertain);
static_assert(thm::classify_httpd_send(1,512).outcome==thm::WebRawOutcome::accepted&&
              thm::classify_httpd_send(1,512).bytes==1);
static_assert(thm::classify_httpd_send(513,512).outcome==thm::WebRawOutcome::uncertain);
static_assert(thm::classify_httpd_trigger_close(ESP_OK)==thm::WebProviderRelease::deferred&&
              thm::classify_httpd_trigger_close(ESP_FAIL)==thm::WebProviderRelease::failed);

using OpenCallback = esp_err_t (*)(httpd_handle_t,int);
using CloseCallback = void (*)(httpd_handle_t,int);
using WorkCallback = void (*)(void*);
using QueueWork = esp_err_t (*)(httpd_handle_t,httpd_work_fn_t,void*);
static_assert(std::is_same_v<httpd_open_func_t,OpenCallback>);
static_assert(std::is_same_v<httpd_close_func_t,CloseCallback>);
static_assert(std::is_same_v<httpd_work_fn_t,WorkCallback>);
static_assert(std::is_same_v<decltype(&httpd_queue_work),QueueWork>);

using FreeContext = void (*)(void*);
using GetTransportContext = void* (*)(httpd_handle_t,int);
using SetTransportContext = void (*)(httpd_handle_t,int,void*,httpd_free_ctx_fn_t);
static_assert(std::is_same_v<httpd_free_ctx_fn_t,FreeContext>);
static_assert(std::is_same_v<decltype(&httpd_sess_get_transport_ctx),GetTransportContext>);
static_assert(std::is_same_v<decltype(&httpd_sess_set_transport_ctx),SetTransportContext>);
