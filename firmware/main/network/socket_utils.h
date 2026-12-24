#pragma once

#include <stdbool.h>
#include <stdint.h>

// Detect a peer that vanished without closing (phone left the Wi-Fi): recv()
// then fails after about idle_s + interval_s * count seconds of silence.
int socket_utils_set_keepalive(int sock, int idle_s, int interval_s, int count);
int socket_utils_bind_udp(uint16_t port, int recv_timeout_sec, int recvbuf_size,
                          uint16_t *bound_port);
int socket_utils_bind_tcp_listener(uint16_t port, int backlog, bool nonblocking,
                                   uint16_t *bound_port);
