#pragma once

#include <esp_err.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char     device_code[128];
    char     user_code[32];
    char     verification_uri[256];
    char     verification_uri_complete[384];
    uint32_t expires_in;
    uint32_t interval;
} github_device_code_t;

typedef enum {
    GITHUB_OAUTH_PENDING = 0,
    GITHUB_OAUTH_SLOW_DOWN,
    GITHUB_OAUTH_GRANTED,
    GITHUB_OAUTH_EXPIRED,
    GITHUB_OAUTH_DENIED,
    GITHUB_OAUTH_CANCELLED,
    GITHUB_OAUTH_ERROR,
} github_oauth_poll_status_t;

typedef struct {
    char login[64];
    char name[96];
    char email[128];
} github_user_t;

typedef struct {
    char full_name[128];     /* owner/repo */
    char default_branch[64]; /* e.g. "main" */
    bool is_private;
} github_repo_t;

typedef enum {
    GITHUB_OAUTH_IDLE = 0,
    GITHUB_OAUTH_REQUESTING_CODE,
    GITHUB_OAUTH_WAIT_USER,
    GITHUB_OAUTH_POLLING,
    GITHUB_OAUTH_SUCCESS,
    GITHUB_OAUTH_FAILED,
} github_oauth_state_t;

/* Callback invoked from the background OAuth task on state transitions.
 * Note: token and user are only valid during GITHUB_OAUTH_SUCCESS and are
 * zeroized immediately after the callback returns. */
typedef void (*github_oauth_cb_t)(github_oauth_state_t state,
                                  const github_device_code_t *dc,
                                  const github_user_t *user,
                                  const char *token,
                                  const char *err_msg,
                                  void *user_ctx);

/* Default GitHub OAuth App Client ID from Kconfig ("" if unset). */
const char *github_oauth_default_client_id(void);

/* Parse POST https://github.com/login/device/code JSON response. */
bool github_oauth_parse_device_code(const char *json, size_t len,
                                    github_device_code_t *out,
                                    char *err, size_t err_sz);

/* Parse POST https://github.com/login/oauth/access_token JSON response.
 * Updates *interval_inout (+5 s or server interval) on SLOW_DOWN. */
github_oauth_poll_status_t github_oauth_parse_token_response(
    const char *json, size_t len,
    char *token_out, size_t token_sz,
    uint32_t *interval_inout,
    char *err, size_t err_sz);

/* Parse GET https://api.github.com/user JSON response. */
bool github_oauth_parse_user(const char *json, size_t len, github_user_t *out);

/* Write <target_dir>/git.cfg atomically via sd_card_write_file().
 * Validates https:// repo_url (no userinfo/newlines), branch name, token,
 * and subpath, and zeroizes transient credential buffers. */
bool github_oauth_write_git_cfg(const char *target_dir,
                                const char *repo_url,
                                const char *branch,
                                const char *token,
                                const char *username,
                                const char *author_name,
                                const char *author_email,
                                const char *subpath);

/* Explicit zeroization helpers using mbedtls_platform_zeroize(). */
void github_oauth_zeroize_device_code(github_device_code_t *dc);
void github_oauth_zeroize_str(char *buf, size_t sz);

/* Synchronous HTTPS helpers (run off the LVGL task). */
esp_err_t github_oauth_request_device_code(const char *client_id,
                                           const char *scope,
                                           github_device_code_t *out,
                                           char *err, size_t err_sz);

github_oauth_poll_status_t github_oauth_poll_token(const char *client_id,
                                                   const char *device_code,
                                                   char *token_out, size_t token_sz,
                                                   uint32_t *interval_inout,
                                                   char *err, size_t err_sz);

esp_err_t github_oauth_fetch_user(const char *token,
                                  github_user_t *out,
                                  char *err, size_t err_sz);

/* Background RFC 8628 Device Flow task. */
esp_err_t github_oauth_start_async(const char *client_id,
                                   github_oauth_cb_t cb,
                                   void *user_ctx);
void github_oauth_cancel_async(void);
bool github_oauth_is_running(void);

/* Parse GET https://api.github.com/user/repos JSON array. */
bool github_oauth_parse_repos(const char *json, size_t len,
                              github_repo_t *out, int max_repos,
                              int *out_count);

/* Synchronous GET https://api.github.com/user/repos. */
esp_err_t github_oauth_list_repos(const char *token,
                                  github_repo_t *out, int max_repos,
                                  int *out_count,
                                  char *err, size_t err_sz);

typedef void (*github_repos_cb_t)(esp_err_t err,
                                  const github_repo_t *repos,
                                  int count,
                                  const char *err_msg,
                                  void *user_ctx);

/* Background repo fetch (caller-safe: copies token before returning). */
esp_err_t github_oauth_list_repos_async(const char *token,
                                        github_repos_cb_t cb,
                                        void *user_ctx);

#ifdef __cplusplus
}
#endif
