#define _POSIX_C_SOURCE 200809L

#include "picohttpd.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define MAX_HTTP_CLIENTS 128

static volatile sig_atomic_t g_http_running = 1;

static void on_sig(int sig)
{
    (void)sig;
    g_http_running = 0;
}

static int send_all(int fd, const char *buf, size_t len)
{
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = write(fd, buf + sent, len - sent);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (n == 0) {
            break;
        }
        sent += (size_t)n;
    }
    return 0;
}

static void handle_client_fd(int cfd, const char *doc_root)
{
    char req_buf[4096];
    ssize_t n = read(cfd, req_buf, sizeof(req_buf) - 1);
    if (n <= 0) {
        return;
    }
    req_buf[n] = '\0';

    HttpRequest req;
    pico_parse_request(req_buf, (size_t)n, &req);

    HttpResponse resp;
    pico_route_request(&req, doc_root, &resp);

    char hdr[512];
    int hlen = snprintf(hdr, sizeof(hdr),
                        "HTTP/1.1 %d %s\r\n"
                        "Content-Type: %s\r\n"
                        "Content-Length: %zu\r\n"
                        "Connection: close\r\n"
                        "X-Content-Type-Options: nosniff\r\n\r\n",
                        resp.status_code,
                        resp.status_text ? resp.status_text : "OK",
                        resp.content_type ? resp.content_type : "text/plain",
                        resp.body_len);
    if (hlen > 0) {
        (void)send_all(cfd, hdr, (size_t)hlen);
        if (strcmp(req.method, "HEAD") != 0 && resp.body && resp.body_len > 0) {
            (void)send_all(cfd, resp.body, resp.body_len);
        }
    }

    pico_response_free(&resp);
}

int pico_serve_http(const char *host, int port, const char *doc_root)
{
    if (port <= 0 || port > 65535) {
        return -1;
    }

    signal(SIGINT, on_sig);
    signal(SIGTERM, on_sig);
    signal(SIGPIPE, SIG_IGN);

    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        perror("socket");
        return -1;
    }

    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)port);
    if (!host || strcmp(host, "0.0.0.0") == 0) {
        addr.sin_addr.s_addr = INADDR_ANY;
    } else if (inet_pton(AF_INET, host, &addr.sin_addr) != 1) {
        close(listen_fd);
        return -1;
    }

    if (bind(listen_fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
        perror("bind");
        close(listen_fd);
        return -1;
    }

    if (listen(listen_fd, 64) != 0) {
        perror("listen");
        close(listen_fd);
        return -1;
    }

    struct pollfd pfds[MAX_HTTP_CLIENTS + 1];
    for (int i = 0; i < MAX_HTTP_CLIENTS + 1; i++) {
        pfds[i].fd = -1;
        pfds[i].events = POLLIN;
        pfds[i].revents = 0;
    }
    pfds[0].fd = listen_fd;

    printf("picohttpd-c listening on http://%s:%d (root: %s)\n",
           host ? host : "0.0.0.0", port, doc_root ? doc_root : ".");
    fflush(stdout);

    while (g_http_running) {
        int ready = poll(pfds, MAX_HTTP_CLIENTS + 1, 1000);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }

        if (pfds[0].revents & POLLIN) {
            int cfd = accept(listen_fd, NULL, NULL);
            if (cfd >= 0) {
                bool placed = false;
                for (int i = 1; i <= MAX_HTTP_CLIENTS; i++) {
                    if (pfds[i].fd < 0) {
                        pfds[i].fd = cfd;
                        pfds[i].events = POLLIN;
                        placed = true;
                        break;
                    }
                }
                if (!placed) {
                    close(cfd);
                }
            }
        }

        for (int i = 1; i <= MAX_HTTP_CLIENTS; i++) {
            if (pfds[i].fd >= 0 && (pfds[i].revents & (POLLIN | POLLHUP | POLLERR))) {
                handle_client_fd(pfds[i].fd, doc_root);
                close(pfds[i].fd);
                pfds[i].fd = -1;
            }
        }
    }

    for (int i = 1; i <= MAX_HTTP_CLIENTS; i++) {
        if (pfds[i].fd >= 0) {
            close(pfds[i].fd);
        }
    }
    close(listen_fd);
    return 0;
}
