#ifndef NET_H
#define NET_H

#include <stddef.h>
#include <stdint.h>

/*
 * Minimal TCP + JSON-lines transport shared by the C nodes.
 * Every message is one JSON object terminated by '\n' and carries the
 * envelope fields: id, type, origin, ts_us (wall-clock microseconds).
 * Structs are never sent in binary form (padding / endianness / ABI).
 */
#define NET_LINE_MAX 4096

typedef struct {
    int fd;
    char buf[NET_LINE_MAX * 2];
    size_t len;
} NetConn;

int net_listen(int port);                                  /* returns fd or -1 */
int net_accept(int lfd, NetConn *c);                       /* 0 ok */
int net_connect(NetConn *c, const char *host, int port, int timeout_ms);
void net_close(NetConn *c);
int net_send_line(NetConn *c, const char *line);           /* adds '\n' */
/* Reads one line (without '\n'). timeout_ms < 0 = block.
 * Returns length, 0 on timeout, -1 on closed/error. */
int net_recv_line(NetConn *c, char *out, size_t cap, int timeout_ms);

/* Flat JSON field extraction (keys are unique in our messages). */
int msg_get_str(const char *json, const char *key, char *out, size_t cap);
int msg_get_num(const char *json, const char *key, double *out);

#endif
