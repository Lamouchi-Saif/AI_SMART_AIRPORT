#define _POSIX_C_SOURCE 200809L
#include "net.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static void nodelay(int fd)
{
    int one = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
}

int net_listen(int port)
{
    struct sockaddr_in a;
    int one = 1, fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons((uint16_t)port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(fd, (struct sockaddr *)&a, sizeof a) < 0 || listen(fd, 16) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

int net_accept(int lfd, NetConn *c)
{
    int fd = accept(lfd, NULL, NULL);
    if (fd < 0) return -1;
    nodelay(fd);
    c->fd = fd;
    c->len = 0;
    return 0;
}

int net_connect(NetConn *c, const char *host, int port, int timeout_ms)
{
    struct sockaddr_in a;
    struct pollfd p;
    int fd, err = 0, flags;
    socklen_t el = sizeof err;
    c->fd = -1;
    c->len = 0;
    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return -1;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons((uint16_t)port);
    if (inet_pton(AF_INET, host, &a.sin_addr) != 1) { close(fd); return -1; }
    flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    if (connect(fd, (struct sockaddr *)&a, sizeof a) < 0) {
        if (errno != EINPROGRESS) { close(fd); return -1; }
        p.fd = fd; p.events = POLLOUT;
        if (poll(&p, 1, timeout_ms) <= 0) { close(fd); return -1; }
        getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &el);
        if (err) { close(fd); return -1; }
    }
    fcntl(fd, F_SETFL, flags);
    nodelay(fd);
    c->fd = fd;
    return 0;
}

void net_close(NetConn *c)
{
    if (c->fd >= 0) close(c->fd);
    c->fd = -1;
}

int net_send_line(NetConn *c, const char *line)
{
    size_t n = strlen(line), off = 0;
    char *b = malloc(n + 1);
    if (!b) return -1;
    memcpy(b, line, n);
    b[n] = '\n';
    while (off < n + 1) {
        ssize_t w = send(c->fd, b + off, n + 1 - off, MSG_NOSIGNAL);
        if (w < 0) { if (errno == EINTR) continue; free(b); return -1; }
        off += (size_t)w;
    }
    free(b);
    return 0;
}

int net_recv_line(NetConn *c, char *out, size_t cap, int timeout_ms)
{
    for (;;) {
        char *nl = memchr(c->buf, '\n', c->len);
        struct pollfd p;
        ssize_t r;
        int pr;
        if (nl) {
            size_t l = (size_t)(nl - c->buf);
            size_t k = l < cap - 1 ? l : cap - 1;
            memcpy(out, c->buf, k);
            out[k] = '\0';
            memmove(c->buf, nl + 1, c->len - l - 1);
            c->len -= l + 1;
            return (int)(k ? k : 1);
        }
        if (c->len == sizeof c->buf) c->len = 0;          /* oversized line: drop */
        p.fd = c->fd; p.events = POLLIN;
        pr = poll(&p, 1, timeout_ms);
        if (pr == 0) return 0;
        if (pr < 0) { if (errno == EINTR) continue; return -1; }
        r = recv(c->fd, c->buf + c->len, sizeof c->buf - c->len, 0);
        if (r <= 0) return -1;
        c->len += (size_t)r;
    }
}

static const char *find_key(const char *json, const char *key)
{
    char pat[64];
    const char *p;
    snprintf(pat, sizeof pat, "\"%s\":", key);
    p = strstr(json, pat);
    return p ? p + strlen(pat) : NULL;
}

int msg_get_str(const char *json, const char *key, char *out, size_t cap)
{
    const char *p = find_key(json, key);
    size_t i = 0;
    if (!p || cap == 0) return -1;
    while (*p == ' ') p++;
    if (*p != '"') return -1;
    p++;
    while (*p && *p != '"' && i < cap - 1) out[i++] = *p++;
    out[i] = '\0';
    return 0;
}

int msg_get_num(const char *json, const char *key, double *out)
{
    const char *p = find_key(json, key);
    char *end;
    if (!p) return -1;
    while (*p == ' ') p++;
    *out = strtod(p, &end);
    return end == p ? -1 : 0;
}
