#define _POSIX_C_SOURCE 200809L

#include "picohttpd.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <unistd.h>

static char *alloc_str(const char *s, size_t *out_len)
{
    size_t len = strlen(s);
    char *copy = malloc(len + 1);
    if (!copy) {
        return NULL;
    }
    memcpy(copy, s, len + 1);
    if (out_len) {
        *out_len = len;
    }
    return copy;
}

static void set_static_resp(HttpResponse *resp, int code, const char *status,
                            const char *ctype, const char *text)
{
    resp->status_code = code;
    resp->status_text = status;
    resp->content_type = ctype;
    resp->body = alloc_str(text, &resp->body_len);
    resp->owns_body = (resp->body != NULL);
}

static void handle_api_sys(HttpResponse *resp)
{
    struct utsname uts;
    const char *sysname = "Linux";
    const char *machine = "unknown";
    if (uname(&uts) == 0) {
        sysname = uts.sysname;
        machine = uts.machine;
    }

    long cores = sysconf(_SC_NPROCESSORS_ONLN);
    if (cores <= 0) {
        cores = 1;
    }

    unsigned long mem_total_kb = 0;
    unsigned long mem_avail_kb = 0;
    FILE *fp = fopen("/proc/meminfo", "r");
    if (fp) {
        char line[256];
        while (fgets(line, sizeof(line), fp)) {
            unsigned long v = 0;
            if (sscanf(line, "MemTotal: %lu kB", &v) == 1) {
                mem_total_kb = v;
            } else if (sscanf(line, "MemAvailable: %lu kB", &v) == 1) {
                mem_avail_kb = v;
            }
        }
        fclose(fp);
    }

    char json[512];
    snprintf(json, sizeof(json),
             "{\"os\":\"%s\",\"arch\":\"%s\",\"cores\":%ld,"
             "\"mem_total_kb\":%lu,\"mem_available_kb\":%lu}\n",
             sysname, machine, cores, mem_total_kb, mem_avail_kb);
    set_static_resp(resp, 200, "OK", "application/json; charset=utf-8", json);
}

void pico_route_request(const HttpRequest *req, const char *doc_root, HttpResponse *resp)
{
    if (!resp) {
        return;
    }
    memset(resp, 0, sizeof(*resp));

    if (!req || !req->valid) {
        set_static_resp(resp, 400, "Bad Request", "application/json; charset=utf-8",
                        "{\"error\":\"malformed_http_request\"}\n");
        return;
    }

    if (strcmp(req->method, "GET") != 0 && strcmp(req->method, "HEAD") != 0) {
        set_static_resp(resp, 405, "Method Not Allowed", "application/json; charset=utf-8",
                        "{\"error\":\"method_not_allowed\"}\n");
        return;
    }

    if (strcmp(req->path, "/health") == 0) {
        set_static_resp(resp, 200, "OK", "application/json; charset=utf-8",
                        "{\"status\":\"ok\",\"server\":\"picohttpd-c\"}\n");
        return;
    }

    if (strcmp(req->path, "/api/sys") == 0) {
        handle_api_sys(resp);
        return;
    }

    char rel[512];
    if (!pico_sanitize_rel_path(req->path, rel, sizeof(rel))) {
        set_static_resp(resp, 403, "Forbidden", "application/json; charset=utf-8",
                        "{\"error\":\"forbidden_path\"}\n");
        return;
    }

    const char *root = (doc_root && *doc_root != '\0') ? doc_root : ".";
    char full_path[1024];
    snprintf(full_path, sizeof(full_path), "%s/%s", root, rel);

    struct stat st;
    if (stat(full_path, &st) != 0 || !S_ISREG(st.st_mode)) {
        set_static_resp(resp, 404, "Not Found", "application/json; charset=utf-8",
                        "{\"error\":\"not_found\"}\n");
        return;
    }

    if (st.st_size < 0 || st.st_size > 8L * 1024L * 1024L) {
        set_static_resp(resp, 413, "Payload Too Large", "application/json; charset=utf-8",
                        "{\"error\":\"file_too_large\"}\n");
        return;
    }

    FILE *fp = fopen(full_path, "rb");
    if (!fp) {
        set_static_resp(resp, 500, "Internal Server Error", "application/json; charset=utf-8",
                        "{\"error\":\"read_failed\"}\n");
        return;
    }

    size_t fsize = (size_t)st.st_size;
    char *buf = malloc(fsize + 1);
    if (!buf) {
        fclose(fp);
        set_static_resp(resp, 500, "Internal Server Error", "application/json; charset=utf-8",
                        "{\"error\":\"out_of_memory\"}\n");
        return;
    }

    size_t nread = fread(buf, 1, fsize, fp);
    fclose(fp);
    buf[nread] = '\0';

    resp->status_code = 200;
    resp->status_text = "OK";
    resp->content_type = pico_mime_type(full_path);
    resp->body = buf;
    resp->body_len = nread;
    resp->owns_body = true;
}

void pico_response_free(HttpResponse *resp)
{
    if (!resp) {
        return;
    }
    if (resp->owns_body && resp->body) {
        free(resp->body);
    }
    memset(resp, 0, sizeof(*resp));
}
