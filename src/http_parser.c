#define _POSIX_C_SOURCE 200809L

#include "picohttpd.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static void copy_bounded(char *dst, size_t dst_size, const char *src)
{
    size_t n = strlen(src);
    if (n >= dst_size) {
        n = dst_size - 1;
    }
    memcpy(dst, src, n);
    dst[n] = '\0';
}

int pico_parse_request(const char *raw, size_t len, HttpRequest *out)
{
    if (!raw || !out || len == 0) {
        return -1;
    }

    memset(out, 0, sizeof(*out));

    const char *line_end = memchr(raw, '\n', len);
    if (!line_end) {
        return -1;
    }

    size_t line_len = (size_t)(line_end - raw);
    if (line_len > 0 && raw[line_len - 1] == '\r') {
        line_len--;
    }
    if (line_len == 0 || line_len >= 600) {
        return -1;
    }

    char line[600];
    memcpy(line, raw, line_len);
    line[line_len] = '\0';

    char *sp1 = strchr(line, ' ');
    if (!sp1) {
        return -1;
    }
    *sp1 = '\0';
    char *path_start = sp1 + 1;
    char *sp2 = strchr(path_start, ' ');
    if (!sp2) {
        return -1;
    }
    *sp2 = '\0';
    const char *ver_start = sp2 + 1;

    if (*line == '\0' || *path_start != '/' || strncmp(ver_start, "HTTP/", 5) != 0) {
        return -1;
    }

    copy_bounded(out->method, sizeof(out->method), line);
    copy_bounded(out->path, sizeof(out->path), path_start);
    copy_bounded(out->version, sizeof(out->version), ver_start);

    /* Strip query string for routing */
    char *q = strchr(out->path, '?');
    if (q) {
        *q = '\0';
    }

    out->valid = true;
    return 0;
}

bool pico_sanitize_rel_path(const char *req_path, char *out_rel, size_t out_size)
{
    if (!req_path || !out_rel || out_size < 16 || req_path[0] != '/') {
        return false;
    }

    /* Reject null-byte / backslash / traversal patterns */
    if (strchr(req_path, '\\') != NULL || strstr(req_path, "..") != NULL) {
        return false;
    }

    const char *p = req_path + 1;
    if (*p == '\0') {
        snprintf(out_rel, out_size, "index.html");
        return true;
    }

    size_t plen = strlen(p);
    if (plen >= out_size) {
        return false;
    }

    memcpy(out_rel, p, plen + 1);
    if (out_rel[plen - 1] == '/') {
        if (plen + strlen("index.html") >= out_size) {
            return false;
        }
        strcat(out_rel, "index.html");
    }
    return true;
}

static bool ends_with_ci(const char *str, const char *suffix)
{
    size_t slen = strlen(str);
    size_t suflen = strlen(suffix);
    if (slen < suflen) {
        return false;
    }
    const char *tail = str + (slen - suflen);
    for (size_t i = 0; i < suflen; i++) {
        if (tolower((unsigned char)tail[i]) != tolower((unsigned char)suffix[i])) {
            return false;
        }
    }
    return true;
}

const char *pico_mime_type(const char *path)
{
    if (!path) {
        return "application/octet-stream";
    }
    if (ends_with_ci(path, ".html") || ends_with_ci(path, ".htm")) {
        return "text/html; charset=utf-8";
    }
    if (ends_with_ci(path, ".css")) {
        return "text/css; charset=utf-8";
    }
    if (ends_with_ci(path, ".js")) {
        return "application/javascript; charset=utf-8";
    }
    if (ends_with_ci(path, ".json")) {
        return "application/json; charset=utf-8";
    }
    if (ends_with_ci(path, ".svg")) {
        return "image/svg+xml";
    }
    if (ends_with_ci(path, ".png")) {
        return "image/png";
    }
    if (ends_with_ci(path, ".txt") || ends_with_ci(path, ".md")) {
        return "text/plain; charset=utf-8";
    }
    return "application/octet-stream";
}
