#pragma once

/* ps_json.h -- Shared bounded JSON helpers (escape, UTF-16 surrogate
 * decoding, depth-limited skip_value, and clamped uint32 parsing). */

#include <cctype>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace ps_json {

static constexpr int kMaxDepth = 32;

inline void skip_ws(const char *&p, const char *end)
{
    while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) {
        p++;
    }
}

inline int hex_digit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

inline bool parse_hex4(const char *&p, const char *end, uint32_t &out)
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

inline void append_utf8(std::string &out, uint32_t cp)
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

inline std::string escape(const std::string &s)
{
    std::string out;
    out.reserve(s.size() + 4);
    for (unsigned char c : s) {
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b";  break;
        case '\f': out += "\\f";  break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:
            if (c < 0x20u) {
                char buf[8];
                snprintf(buf, sizeof(buf), "\\u%04x", c);
                out += buf;
            } else {
                out.push_back((char)c);
            }
            break;
        }
    }
    return out;
}

inline bool parse_string(const char *&p, const char *end, std::string &out)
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
                    /* High surrogate must be followed by \uDC00..\uDFFF. */
                    if (end - p < 6 || p[0] != '\\' || p[1] != 'u') return false;
                    p += 2;
                    uint32_t lo = 0;
                    if (!parse_hex4(p, end, lo)) return false;
                    if (lo < 0xDC00u || lo > 0xDFFFu) return false;
                    uint32_t cp = 0x10000u + (((hi - 0xD800u) << 10) | (lo - 0xDC00u));
                    append_utf8(out, cp);
                } else if (hi >= 0xDC00u && hi <= 0xDFFFu) {
                    /* Lone low surrogate is invalid UTF-16. */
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

inline bool skip_value(const char *&p, const char *end, int depth = 0)
{
    if (depth > kMaxDepth) return false;
    skip_ws(p, end);
    if (p >= end) return false;
    if (*p == '"') {
        std::string dummy;
        return parse_string(p, end, dummy);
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

inline uint32_t clamp_uint32(long long v)
{
    if (v <= 0) return 0u;
    if ((unsigned long long)v > 0xFFFFFFFFULL) return 0xFFFFFFFFu;
    return (uint32_t)v;
}

inline bool parse_uint32(const char *&p, const char *end, uint32_t &out)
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
    } else {
        out = clamp_uint32(v);
    }
    return true;
}

} /* namespace ps_json */
