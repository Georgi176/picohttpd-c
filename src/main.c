#define _POSIX_C_SOURCE 200809L

#include "picohttpd.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_usage(const char *prog)
{
    printf("picohttpd-c - Zero-Dependency HTTP/1.1 Server & JSON Metrics API in C11\n\n");
    printf("Usage:\n");
    printf("  %s serve [--port N] [--root dir]   Start HTTP/1.1 server (default: 8080)\n", prog);
    printf("  %s demo                            Run built-in request routing demo\n", prog);
}

static void run_demo(void)
{
    const char *samples[] = {
        "GET /health HTTP/1.1\r\nHost: localhost\r\n\r\n",
        "GET /api/sys HTTP/1.1\r\nHost: localhost\r\n\r\n",
        "GET /../../etc/passwd HTTP/1.1\r\nHost: localhost\r\n\r\n",
    };

    for (size_t i = 0; i < sizeof(samples) / sizeof(samples[0]); i++) {
        HttpRequest req;
        HttpResponse resp;
        pico_parse_request(samples[i], strlen(samples[i]), &req);
        pico_route_request(&req, "public", &resp);
        printf("[%s] -> %d %s (%s)\n%s\n",
               req.valid ? req.path : "invalid",
               resp.status_code, resp.status_text, resp.content_type,
               resp.body ? resp.body : "");
        pico_response_free(&resp);
    }
}

int main(int argc, char **argv)
{
    if (argc < 2 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        print_usage(argv[0]);
        return 0;
    }

    if (strcmp(argv[1], "demo") == 0) {
        run_demo();
        return 0;
    }

    if (strcmp(argv[1], "serve") == 0) {
        int port = 8080;
        const char *root = "public";
        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
                port = (int)strtol(argv[++i], NULL, 10);
            } else if (strcmp(argv[i], "--root") == 0 && i + 1 < argc) {
                root = argv[++i];
            }
        }
        return pico_serve_http("0.0.0.0", port, root) == 0 ? 0 : 1;
    }

    print_usage(argv[0]);
    return 1;
}
