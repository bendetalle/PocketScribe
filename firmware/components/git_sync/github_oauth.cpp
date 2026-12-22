/* github_oauth.cpp -- Native RFC 8628 GitHub OAuth Device Flow client
 * and atomic git.cfg writer (zero backend relay server). */

#include "github_oauth.h"
#include "git_core.h"

#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>
#include <string>

#include <esp_crt_bundle.h>
#include <esp_http_client.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <mbedtls/platform_util.h>

#include "sd_card.h"
#include "wifi_manager.h"

static const char *TAG = "gh.oauth";

static constexpr size_t kMaxOAuthRespBytes = 16u * 1024u;
static constexpr size_t kMaxReposRespBytes = 128u * 1024u;
static constexpr int    kMaxJsonDepth      = 32;
static constexpr int    kHttpTimeoutMs     = 20000;

#ifndef CONFIG_POCKETSCRIBE_GITHUB_OAUTH_CLIENT_ID
#define CONFIG_POCKETSCRIBE_GITHUB_OAUTH_CLIENT_ID ""
#endif

const char *github_oauth_default_client_id(void)
{
    return CONFIG_POCKETSCRIBE_GITHUB_OAUTH_CLIENT_ID;
}

void github_oauth_zeroize_str(char *buf, size_t sz)
{
    if (buf && sz > 0) {
        mbedtls_platform_zeroize(buf, sz);
    }
}

void github_oauth_zeroize_device_code(github_device_code_t *dc)
{
    if (dc) {
        mbedtls_platform_zeroize(dc, sizeof(*dc));
    }
}

/* ------------------------------------------------------------------ */
/* Bounded JSON helpers                                               */
/* ------------------------------------------------------------------ */

namespace {

void skip_ws(const char *&p, const char *end)
{
    while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
        p++;
    }
}

int hex_digit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool parse_hex4(const char *&p, const char *end, uint32_t &out)
{
    if (end - p < 4) return false;
    uint32_t v = 0;
    for (int i = 0; i < 4; i++) {
        int d = hex_digit(p[i]);
        if (d < 0) return false;
        v = (v << 4) | (uint32_t)d;
    }
    p += 4;
    out = v;
    return true;
}

void append_utf8(std::string &out, uint32_t cp)
{
    if (cp <= 0x7Fu) {
        out.push_back((char)cp);
    } else if (cp <= 0x7FFu) {
        out.push_back((char)(0xC0u | (cp >> 6)));
        out.push_back((char)(0x80u | (cp & 0x3Fu)));
    } else if (cp <= 0xFFFFu) {
        out.push_back((char)(0xE0u | (cp >> 12)));
        out.push_back((char)(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back((char)(0x80u | (cp & 0x3Fu)));
    } else if (cp <= 0x10FFFFu) {
        out.push_back((char)(0xF0u | (cp >> 18)));
        out.push_back((char)(0x80u | ((cp >> 12) & 0x3Fu)));
        out.push_back((char)(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back((char)(0x80u | (cp & 0x3Fu)));
    }
}

bool parse_string(const char *&p, const char *end, std::string &out)
{
    skip_ws(p, end);
    if (p >= end || *p != '"') return false;
    p++;
    out.clear();
    while (p < end) {
        char c = *p++;
        if (c == '"') return true;
        if (c == '\\') {
            if (p >= end) return false;
            char e = *p++;
            switch (e) {
            case '"':  out.push_back('"');  break;
            case '\\': out.push_back('\\'); break;
            case '/':  out.push_back('/');  break;
            case 'b':  out.push_back('\b'); break;
            case 'f':  out.push_back('\f'); break;
            case 'n':  out.push_back('\n'); break;
            case 'r':  out.push_back('\r'); break;
            case 't':  out.push_back('\t'); break;
            case 'u': {
                uint32_t hi = 0;
                if (!parse_hex4(p, end, hi)) return false;
                if (hi >= 0xD800u && hi <= 0xDBFFu) {
                    if (end - p < 6 || p[0] != '\\' || p[1] != 'u') return false;
                    p += 2;
                    uint32_t lo = 0;
                    if (!parse_hex4(p, end, lo)) return false;
                    if (lo < 0xDC00u || lo > 0xDFFFu) return false;
                    uint32_t cp = 0x10000u + (((hi - 0xD800u) << 10) | (lo - 0xDC00u));
                    append_utf8(out, cp);
                } else if (hi >= 0xDC00u && hi <= 0xDFFFu) {
                    return false;
                } else {
                    append_utf8(out, hi);
                }
                break;
            }
            default:
                out.push_back(e);
                break;
            }
        } else {
            out.push_back(c);
        }
    }
    return false;
}

bool skip_value(const char *&p, const char *end, int depth = 0)
{
    if (depth > kMaxJsonDepth) return false;
    skip_ws(p, end);
    if (p >= end) return false;
    if (*p == '"') {
        std::string dummy;
        bool ok = parse_string(p, end, dummy);
        if (!dummy.empty()) mbedtls_platform_zeroize(&dummy[0], dummy.size());
        return ok;
    }
    if (*p == '{') {
        p++;
        skip_ws(p, end);
        if (p < end && *p == '}') { p++; return true; }
        for (;;) {
            std::string k;
            if (!parse_string(p, end, k)) return false;
            skip_ws(p, end);
            if (p >= end || *p != ':') return false;
            p++;
            if (!skip_value(p, end, depth + 1)) return false;
            skip_ws(p, end);
            if (p < end && *p == ',') { p++; continue; }
            if (p < end && *p == '}') { p++; return true; }
            return false;
        }
    }
    if (*p == '[') {
        p++;
        skip_ws(p, end);
        if (p < end && *p == ']') { p++; return true; }
        for (;;) {
            if (!skip_value(p, end, depth + 1)) return false;
            skip_ws(p, end);
            if (p < end && *p == ',') { p++; continue; }
            if (p < end && *p == ']') { p++; return true; }
            return false;
        }
    }
    const char *start = p;
    while (p < end && *p != ',' && *p != '}' && *p != ']' &&
           *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') {
        p++;
    }
    return p > start;
}

bool parse_uint32(const char *&p, const char *end, uint32_t &out)
{
    skip_ws(p, end);
    if (p >= end || (*p != '-' && !std::isdigit((unsigned char)*p))) return false;
    errno = 0;
    char *ep = nullptr;
    long long v = strtoll(p, &ep, 10);
    if (ep == p || ep > end) return false;
    p = ep;
    if (errno == ERANGE) {
        out = (v < 0) ? 0u : 0xFFFFFFFFu;
    } else if (v <= 0) {
        out = 0u;
    } else if ((unsigned long long)v > 0xFFFFFFFFULL) {
        out = 0xFFFFFFFFu;
    } else {
        out = (uint32_t)v;
    }
    return true;
}

bool parse_bool(const char *&p, const char *end, bool &out)
{
    skip_ws(p, end);
    if (end - p >= 4 && memcmp(p, "true", 4) == 0) {
        p += 4;
        out = true;
        return true;
    }
    if (end - p >= 5 && memcmp(p, "false", 5) == 0) {
        p += 5;
        out = false;
        return true;
    }
    return false;
}

bool has_ctrl(const char *s)
{
    if (!s) return false;
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c < 0x20u || c == 0x7Fu) return true;
    }
    return false;
}

bool copy_fit(char *dst, size_t dst_sz, const std::string &src)
{
    if (!dst || dst_sz == 0 || src.size() >= dst_sz) return false;
    memcpy(dst, src.data(), src.size());
    dst[src.size()] = '\0';
    return true;
}

void set_err(char *err, size_t err_sz, const char *msg)
{
    if (err && err_sz > 0) {
        snprintf(err, err_sz, "%s", msg ? msg : "OAuth error");
    }
}

bool valid_https_uri(const char *uri)
{
    return uri && strncasecmp(uri, "https://", 8) == 0 && !has_ctrl(uri);
}

std::string url_encode(const char *s)
{
    static const char hex[] = "0123456789ABCDEF";
    std::string out;
    if (!s) return out;
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
            out.push_back((char)c);
        } else {
            out.push_back('%');
            out.push_back(hex[c >> 4]);
            out.push_back(hex[c & 0x0Fu]);
        }
    }
    return out;
}

} /* namespace */

/* ------------------------------------------------------------------ */
/* JSON Parsers                                                       */
/* ------------------------------------------------------------------ */

bool github_oauth_parse_device_code(const char *json, size_t len,
                                    github_device_code_t *out,
                                    char *err, size_t err_sz)
{
    if (!out) return false;
    github_oauth_zeroize_device_code(out);
    if (!json || len == 0) {
        set_err(err, err_sz, "Empty device code response");
        return false;
    }

    const char *p = json;
    const char *end = json + len;
    skip_ws(p, end);
    if (p >= end || *p != '{') {
        set_err(err, err_sz, "Invalid JSON object");
        return false;
    }
    p++;
    skip_ws(p, end);
    if (p < end && *p == '}') {
        set_err(err, err_sz, "Empty device code JSON");
        return false;
    }

    std::string err_field;
    std::string err_desc;
    bool ok = true;

    for (;;) {
        std::string key;
        if (!parse_string(p, end, key)) { ok = false; break; }
        skip_ws(p, end);
        if (p >= end || *p != ':') { ok = false; break; }
        p++;
        skip_ws(p, end);

        if (key == "device_code" && p < end && *p == '"') {
            std::string val;
            if (!parse_string(p, end, val) || !copy_fit(out->device_code, sizeof(out->device_code), val)) {
                if (!val.empty()) mbedtls_platform_zeroize(&val[0], val.size());
                ok = false;
                break;
            }
            if (!val.empty()) mbedtls_platform_zeroize(&val[0], val.size());
        } else if (key == "user_code" && p < end && *p == '"') {
            std::string val;
            if (!parse_string(p, end, val) || !copy_fit(out->user_code, sizeof(out->user_code), val)) {
                ok = false;
                break;
            }
        } else if (key == "verification_uri" && p < end && *p == '"') {
            std::string val;
            if (!parse_string(p, end, val) || !copy_fit(out->verification_uri, sizeof(out->verification_uri), val)) {
                ok = false;
                break;
            }
        } else if (key == "verification_uri_complete" && p < end && *p == '"') {
            std::string val;
            if (!parse_string(p, end, val)) { ok = false; break; }
            copy_fit(out->verification_uri_complete, sizeof(out->verification_uri_complete), val);
        } else if (key == "expires_in") {
            if (!parse_uint32(p, end, out->expires_in)) { ok = false; break; }
        } else if (key == "interval") {
            if (!parse_uint32(p, end, out->interval)) { ok = false; break; }
        } else if (key == "error" && p < end && *p == '"') {
            if (!parse_string(p, end, err_field)) { ok = false; break; }
        } else if (key == "error_description" && p < end && *p == '"') {
            if (!parse_string(p, end, err_desc)) { ok = false; break; }
        } else {
            if (!skip_value(p, end, 1)) { ok = false; break; }
        }

        skip_ws(p, end);
        if (p < end && *p == ',') { p++; continue; }
        if (p < end && *p == '}') { p++; break; }
        ok = false;
        break;
    }

    if (!ok) {
        github_oauth_zeroize_device_code(out);
        set_err(err, err_sz, "Malformed device code JSON");
        return false;
    }
    if (!err_field.empty()) {
        github_oauth_zeroize_device_code(out);
        set_err(err, err_sz, !err_desc.empty() ? err_desc.c_str() : err_field.c_str());
        return false;
    }
    if (out->device_code[0] == '\0' || out->user_code[0] == '\0' ||
        has_ctrl(out->device_code) || has_ctrl(out->user_code) ||
        !valid_https_uri(out->verification_uri) || out->expires_in == 0) {
        github_oauth_zeroize_device_code(out);
        set_err(err, err_sz, "Incomplete or invalid device code payload");
        return false;
    }
    if (out->verification_uri_complete[0] != '\0' &&
        !valid_https_uri(out->verification_uri_complete)) {
        out->verification_uri_complete[0] = '\0';
    }
    if (out->interval == 0) out->interval = 5;
    return true;
}

github_oauth_poll_status_t github_oauth_parse_token_response(
    const char *json, size_t len,
    char *token_out, size_t token_sz,
    uint32_t *interval_inout,
    char *err, size_t err_sz)
{
    if (token_out && token_sz > 0) mbedtls_platform_zeroize(token_out, token_sz);
    if (!json || len == 0) {
        set_err(err, err_sz, "Empty token response");
        return GITHUB_OAUTH_ERROR;
    }

    const char *p = json;
    const char *end = json + len;
    skip_ws(p, end);
    if (p >= end || *p != '{') {
        set_err(err, err_sz, "Invalid token JSON");
        return GITHUB_OAUTH_ERROR;
    }
    p++;
    skip_ws(p, end);
    if (p < end && *p == '}') {
        set_err(err, err_sz, "Empty token JSON");
        return GITHUB_OAUTH_ERROR;
    }

    std::string tok;
    std::string err_field;
    std::string err_desc;
    uint32_t srv_interval = 0;
    bool ok = true;

    for (;;) {
        std::string key;
        if (!parse_string(p, end, key)) { ok = false; break; }
        skip_ws(p, end);
        if (p >= end || *p != ':') { ok = false; break; }
        p++;
        skip_ws(p, end);

        if (key == "access_token" && p < end && *p == '"') {
            if (!parse_string(p, end, tok)) { ok = false; break; }
        } else if (key == "error" && p < end && *p == '"') {
            if (!parse_string(p, end, err_field)) { ok = false; break; }
        } else if (key == "error_description" && p < end && *p == '"') {
            if (!parse_string(p, end, err_desc)) { ok = false; break; }
        } else if (key == "interval") {
            if (!parse_uint32(p, end, srv_interval)) { ok = false; break; }
        } else {
            if (!skip_value(p, end, 1)) { ok = false; break; }
        }

        skip_ws(p, end);
        if (p < end && *p == ',') { p++; continue; }
        if (p < end && *p == '}') { p++; break; }
        ok = false;
        break;
    }

    github_oauth_poll_status_t st = GITHUB_OAUTH_ERROR;
    if (!ok) {
        set_err(err, err_sz, "Malformed token JSON");
    } else if (!tok.empty()) {
        if (has_ctrl(tok.c_str()) || !token_out || !copy_fit(token_out, token_sz, tok)) {
            set_err(err, err_sz, "Invalid or oversized access token");
            st = GITHUB_OAUTH_ERROR;
        } else {
            st = GITHUB_OAUTH_GRANTED;
        }
    } else if (err_field == "authorization_pending") {
        st = GITHUB_OAUTH_PENDING;
    } else if (err_field == "slow_down") {
        if (interval_inout) {
            uint32_t next = (*interval_inout > 0 ? *interval_inout : 5u) + 5u;
            if (srv_interval > next) next = srv_interval;
            if (next > 60u) next = 60u;
            *interval_inout = next;
        }
        st = GITHUB_OAUTH_SLOW_DOWN;
    } else if (err_field == "expired_token") {
        set_err(err, err_sz, "Device code expired");
        st = GITHUB_OAUTH_EXPIRED;
    } else if (err_field == "access_denied") {
        set_err(err, err_sz, "Authorization denied");
        st = GITHUB_OAUTH_DENIED;
    } else if (!err_field.empty()) {
        set_err(err, err_sz, !err_desc.empty() ? err_desc.c_str() : err_field.c_str());
        st = GITHUB_OAUTH_ERROR;
    } else {
        set_err(err, err_sz, "Missing access_token in response");
        st = GITHUB_OAUTH_ERROR;
    }

    if (!tok.empty()) mbedtls_platform_zeroize(&tok[0], tok.size());
    return st;
}

bool github_oauth_parse_user(const char *json, size_t len, github_user_t *out)
{
    if (!out) return false;
    memset(out, 0, sizeof(*out));
    if (!json || len == 0) return false;

    const char *p = json;
    const char *end = json + len;
    skip_ws(p, end);
    if (p >= end || *p != '{') return false;
    p++;
    skip_ws(p, end);
    if (p < end && *p == '}') return false;

    bool ok = true;
    for (;;) {
        std::string key;
        if (!parse_string(p, end, key)) { ok = false; break; }
        skip_ws(p, end);
        if (p >= end || *p != ':') { ok = false; break; }
        p++;
        skip_ws(p, end);

        if (key == "login" && p < end && *p == '"') {
            std::string val;
            if (!parse_string(p, end, val)) { ok = false; break; }
            if (!has_ctrl(val.c_str())) copy_fit(out->login, sizeof(out->login), val);
        } else if (key == "name" && p < end && *p == '"') {
            std::string val;
            if (!parse_string(p, end, val)) { ok = false; break; }
            if (!has_ctrl(val.c_str())) copy_fit(out->name, sizeof(out->name), val);
        } else if (key == "email" && p < end && *p == '"') {
            std::string val;
            if (!parse_string(p, end, val)) { ok = false; break; }
            if (!has_ctrl(val.c_str())) copy_fit(out->email, sizeof(out->email), val);
        } else {
            if (!skip_value(p, end, 1)) { ok = false; break; }
        }

        skip_ws(p, end);
        if (p < end && *p == ',') { p++; continue; }
        if (p < end && *p == '}') { p++; break; }
        ok = false;
        break;
    }

    if (!ok || out->login[0] == '\0') {
        memset(out, 0, sizeof(*out));
        return false;
    }
    if (out->name[0] == '\0') {
        snprintf(out->name, sizeof(out->name), "%s", out->login);
    }
    return true;
}

bool github_oauth_parse_repos(const char *json, size_t len,
                              github_repo_t *out, int max_repos,
                              int *out_count)
{
    if (out_count) *out_count = 0;
    if (!json || len == 0 || !out || max_repos <= 0 || !out_count) return false;

    const char *p = json;
    const char *end = json + len;
    skip_ws(p, end);
    if (p >= end || *p != '[') return false;
    p++;
    skip_ws(p, end);
    if (p < end && *p == ']') {
        *out_count = 0;
        return true;
    }

    int count = 0;
    for (;;) {
        skip_ws(p, end);
        if (p >= end || *p != '{') return false;
        p++;
        skip_ws(p, end);

        github_repo_t r;
        memset(&r, 0, sizeof(r));
        if (p < end && *p == '}') {
            p++;
        } else {
            for (;;) {
                std::string key;
                if (!parse_string(p, end, key)) return false;
                skip_ws(p, end);
                if (p >= end || *p != ':') return false;
                p++;
                skip_ws(p, end);

                if (key == "full_name" && p < end && *p == '"') {
                    std::string val;
                    if (!parse_string(p, end, val)) return false;
                    if (!has_ctrl(val.c_str())) copy_fit(r.full_name, sizeof(r.full_name), val);
                } else if (key == "default_branch" && p < end && *p == '"') {
                    std::string val;
                    if (!parse_string(p, end, val)) return false;
                    if (!has_ctrl(val.c_str())) copy_fit(r.default_branch, sizeof(r.default_branch), val);
                } else if (key == "private") {
                    if (!parse_bool(p, end, r.is_private)) {
                        if (!skip_value(p, end, 2)) return false;
                    }
                } else {
                    if (!skip_value(p, end, 2)) return false;
                }

                skip_ws(p, end);
                if (p < end && *p == ',') { p++; continue; }
                if (p < end && *p == '}') { p++; break; }
                return false;
            }
        }

        if (r.full_name[0] != '\0' && count < max_repos) {
            if (r.default_branch[0] == '\0') {
                snprintf(r.default_branch, sizeof(r.default_branch), "%s", "main");
            }
            out[count++] = r;
        }

        skip_ws(p, end);
        if (p < end && *p == ',') { p++; continue; }
        if (p < end && *p == ']') { p++; break; }
        return false;
    }

    *out_count = count;
    return true;
}

/* ------------------------------------------------------------------ */
/* Atomic git.cfg writer                                              */
/* ------------------------------------------------------------------ */

bool github_oauth_write_git_cfg(const char *target_dir,
                                const char *repo_url,
                                const char *branch,
                                const char *token,
                                const char *username,
                                const char *author_name,
                                const char *author_email,
                                const char *subpath)
{
    if (!target_dir || !target_dir[0] || !repo_url || !repo_url[0]) return false;
    if (strncasecmp(repo_url, "https://", 8) != 0 || has_ctrl(repo_url)) return false;

    /* Reject userinfo in repo_url (e.g. https://user@github.com/...). */
    const char *auth = repo_url + 8;
    const char *slash = strchr(auth, '/');
    const char *at = strchr(auth, '@');
    if (at && (!slash || at < slash)) return false;

    const char *br = (branch && branch[0]) ? branch : "main";
    if (has_ctrl(br) || !git_branch_name_ok(br)) return false;

    if (token && has_ctrl(token)) return false;
    if (username && has_ctrl(username)) return false;
    if (author_name && has_ctrl(author_name)) return false;
    if (author_email && has_ctrl(author_email)) return false;

    std::string norm_sub;
    if (subpath && subpath[0]) {
        if (has_ctrl(subpath)) return false;
        const char *s = subpath;
        while (*s == '/') s++;
        norm_sub = s;
        while (!norm_sub.empty() && norm_sub.back() == '/') norm_sub.pop_back();
        /* Reject ".." path traversal segments. */
        size_t pos = 0;
        while (pos < norm_sub.size()) {
            size_t next = norm_sub.find('/', pos);
            std::string seg = (next == std::string::npos)
                ? norm_sub.substr(pos)
                : norm_sub.substr(pos, next - pos);
            if (seg == "." || seg == "..") return false;
            if (next == std::string::npos) break;
            pos = next + 1;
        }
    }

    std::string cfg;
    cfg.reserve(512);
    cfg += "repo_url=";
    cfg += repo_url;
    cfg += "\nbranch=";
    cfg += br;
    cfg += "\n";
    if (token && token[0]) {
        cfg += "token=";
        cfg += token;
        cfg += "\n";
    }
    if (username && username[0]) {
        cfg += "username=";
        cfg += username;
        cfg += "\n";
    }
    if (author_name && author_name[0]) {
        cfg += "author_name=";
        cfg += author_name;
        cfg += "\n";
    }
    if (author_email && author_email[0]) {
        cfg += "author_email=";
        cfg += author_email;
        cfg += "\n";
    }
    if (!norm_sub.empty()) {
        cfg += "path=";
        cfg += norm_sub;
        cfg += "\n";
    }

    std::string path = target_dir;
    while (path.size() > 1 && path.back() == '/') path.pop_back();
    path += "/git.cfg";

    esp_err_t werr = sd_card_write_file(path.c_str(), cfg.data(), cfg.size());
    if (!cfg.empty()) mbedtls_platform_zeroize(&cfg[0], cfg.size());
    return werr == ESP_OK;
}

/* ------------------------------------------------------------------ */
/* HTTPS Transport                                                    */
/* ------------------------------------------------------------------ */

namespace {

esp_err_t oauth_http_req(const char *url,
                         esp_http_client_method_t method,
                         const char *content_type,
                         const char *auth_bearer,
                         const char *accept_hdr,
                         const char *body,
                         size_t body_len,
                         size_t max_resp_bytes,
                         std::string &resp_out,
                         int *status_out,
                         char *err,
                         size_t err_sz)
{
    resp_out.clear();
    if (status_out) *status_out = 0;
    if (!valid_https_uri(url)) {
        set_err(err, err_sz, "Refusing non-HTTPS URL");
        return ESP_ERR_INVALID_ARG;
    }

    bool try_v6 = wifi_manager_has_global_ipv6();
    esp_http_client_handle_t c = NULL;
    esp_err_t open_err = ESP_FAIL;

    for (int attempt = 0; attempt < (try_v6 ? 2 : 1); attempt++) {
        esp_http_client_addr_type_t at =
            (attempt == 0 && try_v6) ? HTTP_ADDR_TYPE_INET6 : HTTP_ADDR_TYPE_UNSPEC;
        esp_http_client_config_t cfg = {};
        cfg.url = url;
        cfg.method = method;
        cfg.crt_bundle_attach = esp_crt_bundle_attach;
        cfg.timeout_ms = kHttpTimeoutMs;
        cfg.buffer_size = 4096;
        cfg.buffer_size_tx = 2048;
        cfg.addr_type = at;

        c = esp_http_client_init(&cfg);
        if (!c) {
            set_err(err, err_sz, "HTTP init failed");
            return ESP_ERR_NO_MEM;
        }
        esp_http_client_set_header(c, "User-Agent", "pocketscribe-1.0");
        esp_http_client_set_header(c, "Accept-Encoding", "identity");
        esp_http_client_set_header(c, "Accept", accept_hdr ? accept_hdr : "application/json");
        if (content_type) {
            esp_http_client_set_header(c, "Content-Type", content_type);
        }
        if (auth_bearer && auth_bearer[0]) {
            std::string hdr = std::string("Bearer ") + auth_bearer;
            esp_http_client_set_header(c, "Authorization", hdr.c_str());
            mbedtls_platform_zeroize(&hdr[0], hdr.size());
        }

        open_err = esp_http_client_open(c, (int)body_len);
        if (open_err == ESP_OK) break;
        esp_http_client_cleanup(c);
        c = NULL;
    }

    if (!c) {
        set_err(err, err_sz, esp_err_to_name(open_err));
        return open_err;
    }

    if (body && body_len > 0) {
        int written = esp_http_client_write(c, body, (int)body_len);
        if (written != (int)body_len) {
            esp_http_client_close(c);
            esp_http_client_cleanup(c);
            set_err(err, err_sz, "HTTP write failed");
            return ESP_FAIL;
        }
    }

    if (esp_http_client_fetch_headers(c) < 0) {
        esp_http_client_close(c);
        esp_http_client_cleanup(c);
        set_err(err, err_sz, "HTTP header read failed");
        return ESP_FAIL;
    }

    int status = esp_http_client_get_status_code(c);
    if (status_out) *status_out = status;

    char rb[512];
    for (;;) {
        int n = esp_http_client_read(c, rb, sizeof(rb));
        if (n < 0) {
            mbedtls_platform_zeroize(rb, sizeof(rb));
            esp_http_client_close(c);
            esp_http_client_cleanup(c);
            if (!resp_out.empty()) mbedtls_platform_zeroize(&resp_out[0], resp_out.size());
            resp_out.clear();
            set_err(err, err_sz, "HTTP body read failed");
            return ESP_FAIL;
        }
        if (n == 0) break;
        if (resp_out.size() + (size_t)n > max_resp_bytes) {
            mbedtls_platform_zeroize(rb, sizeof(rb));
            esp_http_client_close(c);
            esp_http_client_cleanup(c);
            if (!resp_out.empty()) mbedtls_platform_zeroize(&resp_out[0], resp_out.size());
            resp_out.clear();
            set_err(err, err_sz, "OAuth response too large");
            return ESP_ERR_NO_MEM;
        }
        resp_out.append(rb, (size_t)n);
    }
    mbedtls_platform_zeroize(rb, sizeof(rb));
    esp_http_client_close(c);
    esp_http_client_cleanup(c);
    return ESP_OK;
}

} /* namespace */

esp_err_t github_oauth_request_device_code(const char *client_id,
                                           const char *scope,
                                           github_device_code_t *out,
                                           char *err, size_t err_sz)
{
    const char *cid = (client_id && client_id[0]) ? client_id : github_oauth_default_client_id();
    if (!cid || !cid[0]) {
        set_err(err, err_sz, "GitHub OAuth client_id not configured");
        return ESP_ERR_INVALID_ARG;
    }
    const char *sc = (scope && scope[0]) ? scope : "repo";
    std::string body = "client_id=" + url_encode(cid) + "&scope=" + url_encode(sc);

    std::string resp;
    int status = 0;
    esp_err_t e = oauth_http_req("https://github.com/login/device/code",
                                 HTTP_METHOD_POST,
                                 "application/x-www-form-urlencoded",
                                 NULL,
                                 "application/json",
                                 body.data(), body.size(),
                                 kMaxOAuthRespBytes,
                                 resp, &status, err, err_sz);
    if (e != ESP_OK) return e;
    if (status < 200 || status >= 300) {
        if (!resp.empty()) mbedtls_platform_zeroize(&resp[0], resp.size());
        char msg[64];
        snprintf(msg, sizeof(msg), "GitHub HTTP %d", status);
        set_err(err, err_sz, msg);
        return ESP_FAIL;
    }

    bool parsed = github_oauth_parse_device_code(resp.data(), resp.size(), out, err, err_sz);
    if (!resp.empty()) mbedtls_platform_zeroize(&resp[0], resp.size());
    return parsed ? ESP_OK : ESP_FAIL;
}

github_oauth_poll_status_t github_oauth_poll_token(const char *client_id,
                                                   const char *device_code,
                                                   char *token_out, size_t token_sz,
                                                   uint32_t *interval_inout,
                                                   char *err, size_t err_sz)
{
    const char *cid = (client_id && client_id[0]) ? client_id : github_oauth_default_client_id();
    if (!cid || !cid[0] || !device_code || !device_code[0]) {
        set_err(err, err_sz, "Invalid OAuth poll parameters");
        return GITHUB_OAUTH_ERROR;
    }

    std::string body = "client_id=" + url_encode(cid) +
                       "&device_code=" + url_encode(device_code) +
                       "&grant_type=urn%3Aietf%3Aparams%3Aoauth%3Agrant-type%3Adevice_code";
    std::string resp;
    int status = 0;
    esp_err_t e = oauth_http_req("https://github.com/login/oauth/access_token",
                                 HTTP_METHOD_POST,
                                 "application/x-www-form-urlencoded",
                                 NULL,
                                 "application/json",
                                 body.data(), body.size(),
                                 kMaxOAuthRespBytes,
                                 resp, &status, err, err_sz);
    if (!body.empty()) mbedtls_platform_zeroize(&body[0], body.size());
    if (e != ESP_OK) return GITHUB_OAUTH_ERROR;
    if (status < 200 || status >= 500) {
        if (!resp.empty()) mbedtls_platform_zeroize(&resp[0], resp.size());
        char msg[64];
        snprintf(msg, sizeof(msg), "GitHub HTTP %d", status);
        set_err(err, err_sz, msg);
        return GITHUB_OAUTH_ERROR;
    }

    github_oauth_poll_status_t st = github_oauth_parse_token_response(
        resp.data(), resp.size(), token_out, token_sz, interval_inout, err, err_sz);
    if (!resp.empty()) mbedtls_platform_zeroize(&resp[0], resp.size());
    return st;
}

esp_err_t github_oauth_fetch_user(const char *token,
                                  github_user_t *out,
                                  char *err, size_t err_sz)
{
    if (!token || !token[0] || !out) return ESP_ERR_INVALID_ARG;
    std::string resp;
    int status = 0;
    esp_err_t e = oauth_http_req("https://api.github.com/user",
                                 HTTP_METHOD_GET,
                                 NULL,
                                 token,
                                 "application/vnd.github+json",
                                 NULL, 0,
                                 kMaxOAuthRespBytes,
                                 resp, &status, err, err_sz);
    if (e != ESP_OK) return e;
    if (status < 200 || status >= 300) {
        char msg[64];
        snprintf(msg, sizeof(msg), "GitHub user HTTP %d", status);
        set_err(err, err_sz, msg);
        return ESP_FAIL;
    }
    if (!github_oauth_parse_user(resp.data(), resp.size(), out)) {
        set_err(err, err_sz, "Failed to parse GitHub user");
        return ESP_FAIL;
    }
    return ESP_OK;
}

/* ------------------------------------------------------------------ */
/* Background Device Flow Worker                                      */
/* ------------------------------------------------------------------ */

namespace {

struct OAuthJob {
    char client_id[96];
    github_oauth_cb_t cb;
    void *user_ctx;
};

volatile int s_running = 0;
volatile int s_cancel  = 0;

void oauth_worker(void *arg)
{
    OAuthJob *job = (OAuthJob *)arg;
    github_device_code_t dc;
    github_user_t user;
    char token[256];
    char err[128];

    memset(&dc, 0, sizeof(dc));
    memset(&user, 0, sizeof(user));
    memset(token, 0, sizeof(token));
    memset(err, 0, sizeof(err));

    auto notify = [&](github_oauth_state_t st, const github_device_code_t *d,
                      const github_user_t *u, const char *t, const char *e) {
        if (job->cb) job->cb(st, d, u, t, e, job->user_ctx);
    };

    notify(GITHUB_OAUTH_REQUESTING_CODE, NULL, NULL, NULL, NULL);

    if (__atomic_load_n(&s_cancel, __ATOMIC_ACQUIRE)) {
        notify(GITHUB_OAUTH_FAILED, NULL, NULL, NULL, "Cancelled");
        goto done;
    }

    if (github_oauth_request_device_code(job->client_id, "repo", &dc, err, sizeof(err)) != ESP_OK) {
        notify(GITHUB_OAUTH_FAILED, NULL, NULL, NULL, err[0] ? err : "Device code request failed");
        goto done;
    }

    notify(GITHUB_OAUTH_WAIT_USER, &dc, NULL, NULL, NULL);

    {
        uint32_t interval = dc.interval > 0 ? dc.interval : 5u;
        int64_t deadline_us = esp_timer_get_time() + (int64_t)dc.expires_in * 1000000LL;

        while (!__atomic_load_n(&s_cancel, __ATOMIC_ACQUIRE)) {
            /* Sleep in 250 ms slices so cancel is responsive. */
            uint32_t wait_ms = interval * 1000u;
            for (uint32_t elapsed = 0; elapsed < wait_ms; elapsed += 250u) {
                if (__atomic_load_n(&s_cancel, __ATOMIC_ACQUIRE)) break;
                uint32_t step = (wait_ms - elapsed < 250u) ? (wait_ms - elapsed) : 250u;
                vTaskDelay(pdMS_TO_TICKS(step));
            }
            if (__atomic_load_n(&s_cancel, __ATOMIC_ACQUIRE)) {
                notify(GITHUB_OAUTH_FAILED, &dc, NULL, NULL, "Cancelled");
                goto done;
            }
            if (esp_timer_get_time() >= deadline_us) {
                notify(GITHUB_OAUTH_FAILED, &dc, NULL, NULL, "Device code expired");
                goto done;
            }

            notify(GITHUB_OAUTH_POLLING, &dc, NULL, NULL, NULL);
            github_oauth_poll_status_t pst = github_oauth_poll_token(
                job->client_id, dc.device_code, token, sizeof(token), &interval, err, sizeof(err));

            if (pst == GITHUB_OAUTH_GRANTED) {
                if (github_oauth_fetch_user(token, &user, err, sizeof(err)) != ESP_OK) {
                    ESP_LOGW(TAG, "GitHub user profile fetch failed: %s", err);
                }
                notify(GITHUB_OAUTH_SUCCESS, &dc, &user, token, NULL);
                goto done;
            }
            if (pst == GITHUB_OAUTH_PENDING || pst == GITHUB_OAUTH_SLOW_DOWN) {
                continue;
            }
            notify(GITHUB_OAUTH_FAILED, &dc, NULL, NULL, err[0] ? err : "Authorization failed");
            goto done;
        }
        notify(GITHUB_OAUTH_FAILED, &dc, NULL, NULL, "Cancelled");
    }

done:
    github_oauth_zeroize_device_code(&dc);
    github_oauth_zeroize_str(token, sizeof(token));
    mbedtls_platform_zeroize(&user, sizeof(user));
    free(job);
    __atomic_store_n(&s_running, 0, __ATOMIC_RELEASE);
    vTaskDelete(NULL);
}

} /* namespace */

esp_err_t github_oauth_start_async(const char *client_id,
                                   github_oauth_cb_t cb,
                                   void *user_ctx)
{
    const char *cid = (client_id && client_id[0]) ? client_id : github_oauth_default_client_id();
    if (!cid || !cid[0]) return ESP_ERR_INVALID_ARG;
    if (__atomic_exchange_n(&s_running, 1, __ATOMIC_ACQ_REL) != 0) {
        return ESP_ERR_INVALID_STATE;
    }
    __atomic_store_n(&s_cancel, 0, __ATOMIC_RELEASE);

    OAuthJob *job = (OAuthJob *)calloc(1, sizeof(OAuthJob));
    if (!job) {
        __atomic_store_n(&s_running, 0, __ATOMIC_RELEASE);
        return ESP_ERR_NO_MEM;
    }
    snprintf(job->client_id, sizeof(job->client_id), "%s", cid);
    job->cb = cb;
    job->user_ctx = user_ctx;

    if (xTaskCreate(oauth_worker, "gh_oauth", 8192, job, 3, NULL) != pdPASS) {
        free(job);
        __atomic_store_n(&s_running, 0, __ATOMIC_RELEASE);
        return ESP_FAIL;
    }
    return ESP_OK;
}

void github_oauth_cancel_async(void)
{
    __atomic_store_n(&s_cancel, 1, __ATOMIC_RELEASE);
}

bool github_oauth_is_running(void)
{
    return __atomic_load_n(&s_running, __ATOMIC_ACQUIRE) != 0;
}

esp_err_t github_oauth_list_repos(const char *token,
                                  github_repo_t *out, int max_repos,
                                  int *out_count,
                                  char *err, size_t err_sz)
{
    if (out_count) *out_count = 0;
    if (!token || !token[0] || !out || max_repos <= 0 || !out_count) {
        return ESP_ERR_INVALID_ARG;
    }
    std::string resp;
    int status = 0;
    esp_err_t e = oauth_http_req(
        "https://api.github.com/user/repos?sort=updated&per_page=20&affiliation=owner,collaborator,organization_member",
        HTTP_METHOD_GET,
        NULL,
        token,
        "application/vnd.github+json",
        NULL, 0,
        kMaxReposRespBytes,
        resp, &status, err, err_sz);
    if (e != ESP_OK) return e;
    if (status < 200 || status >= 300) {
        char msg[64];
        snprintf(msg, sizeof(msg), "GitHub repos HTTP %d", status);
        set_err(err, err_sz, msg);
        return ESP_FAIL;
    }
    if (!github_oauth_parse_repos(resp.data(), resp.size(), out, max_repos, out_count)) {
        set_err(err, err_sz, "Failed to parse GitHub repos");
        return ESP_FAIL;
    }
    return ESP_OK;
}

namespace {

struct ReposJob {
    char token[256];
    github_repos_cb_t cb;
    void *user_ctx;
};

void repos_worker(void *arg)
{
    ReposJob *job = (ReposJob *)arg;
    static constexpr int kMaxFetchRepos = 20;
    github_repo_t *repos = (github_repo_t *)calloc(kMaxFetchRepos, sizeof(github_repo_t));
    int count = 0;
    char err[128] = {};
    esp_err_t e = ESP_ERR_NO_MEM;
    if (repos) {
        e = github_oauth_list_repos(job->token, repos, kMaxFetchRepos, &count, err, sizeof(err));
    } else {
        snprintf(err, sizeof(err), "Out of memory");
    }
    if (job->cb) {
        job->cb(e, repos, count, err, job->user_ctx);
    }
    free(repos);
    github_oauth_zeroize_str(job->token, sizeof(job->token));
    free(job);
    vTaskDelete(NULL);
}

} /* namespace */

esp_err_t github_oauth_list_repos_async(const char *token,
                                        github_repos_cb_t cb,
                                        void *user_ctx)
{
    if (!token || !token[0] || !cb) return ESP_ERR_INVALID_ARG;
    ReposJob *job = (ReposJob *)calloc(1, sizeof(ReposJob));
    if (!job) return ESP_ERR_NO_MEM;
    snprintf(job->token, sizeof(job->token), "%s", token);
    job->cb = cb;
    job->user_ctx = user_ctx;
    if (xTaskCreate(repos_worker, "gh_repos", 8192, job, 3, NULL) != pdPASS) {
        github_oauth_zeroize_str(job->token, sizeof(job->token));
        free(job);
        return ESP_FAIL;
    }
    return ESP_OK;
}
