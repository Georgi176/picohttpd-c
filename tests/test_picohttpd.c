#include "picohttpd.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_http_parser(void)
{
    HttpRequest req;
    const char *raw = "GET /api/sys?fmt=json HTTP/1.1\r\nHost: localhost\r\n\r\n";
    assert(pico_parse_request(raw, strlen(raw), &req) == 0);
    assert(req.valid);
    assert(strcmp(req.method, "GET") == 0);
    assert(strcmp(req.path, "/api/sys") == 0);
    assert(strcmp(req.version, "HTTP/1.1") == 0);

    HttpRequest bad;
    assert(pico_parse_request("GARBAGE\r\n", 9, &bad) != 0);
    assert(!bad.valid);
}

static void test_path_traversal_and_mime(void)
{
    char rel[256];
    assert(pico_sanitize_rel_path("/", rel, sizeof(rel)));
    assert(strcmp(rel, "index.html") == 0);

    assert(pico_sanitize_rel_path("/styles/app.css", rel, sizeof(rel)));
    assert(strcmp(rel, "styles/app.css") == 0);

    assert(!pico_sanitize_rel_path("/../../etc/passwd", rel, sizeof(rel)));
    assert(!pico_sanitize_rel_path("/foo\\..\\bar", rel, sizeof(rel)));

    assert(strstr(pico_mime_type("index.html"), "text/html") != NULL);
    assert(strstr(pico_mime_type("data.json"), "application/json") != NULL);
    assert(strstr(pico_mime_type("app.js"), "application/javascript") != NULL);
}

static void test_routing_and_endpoints(void)
{
    HttpRequest req;
    HttpResponse resp;

    assert(pico_parse_request("GET /health HTTP/1.1\r\n\r\n", 24, &req) == 0);
    pico_route_request(&req, "public", &resp);
    assert(resp.status_code == 200);
    assert(strstr(resp.body, "\"status\":\"ok\"") != NULL);
    pico_response_free(&resp);

    assert(pico_parse_request("GET /api/sys HTTP/1.1\r\n\r\n", 25, &req) == 0);
    pico_route_request(&req, "public", &resp);
    assert(resp.status_code == 200);
    assert(strstr(resp.body, "\"cores\":") != NULL);
    pico_response_free(&resp);

    assert(pico_parse_request("GET /../secret HTTP/1.1\r\n\r\n", 27, &req) == 0);
    pico_route_request(&req, "public", &resp);
    assert(resp.status_code == 403);
    pico_response_free(&resp);

    assert(pico_parse_request("POST /health HTTP/1.1\r\n\r\n", 25, &req) == 0);
    pico_route_request(&req, "public", &resp);
    assert(resp.status_code == 405);
    pico_response_free(&resp);
}

int main(void)
{
    test_http_parser();
    test_path_traversal_and_mime();
    test_routing_and_endpoints();
    printf("All picohttpd-c tests passed!\n");
    return 0;
}
