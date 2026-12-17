#ifndef PICOHTTPD_H
#define PICOHTTPD_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    char method[16];
    char path[512];
    char version[16];
    bool valid;
} HttpRequest;

typedef struct {
    int status_code;
    const char *status_text;
    const char *content_type;
    char *body;
    size_t body_len;
    bool owns_body;
} HttpResponse;

int pico_parse_request(const char *raw, size_t len, HttpRequest *out);
bool pico_sanitize_rel_path(const char *req_path, char *out_rel, size_t out_size);
const char *pico_mime_type(const char *path);

void pico_route_request(const HttpRequest *req, const char *doc_root, HttpResponse *resp);
void pico_response_free(HttpResponse *resp);

int pico_serve_http(const char *host, int port, const char *doc_root);

#endif /* PICOHTTPD_H */
