// Type-only SDK witness. No app_main, API calls, data objects or runtime.
#include <esp_http_server.h>
#include <cstddef>
#include <type_traits>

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
