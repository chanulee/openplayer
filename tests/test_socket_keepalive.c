// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#include "socket_utils.h"
#include <assert.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>
static int get(int s, int level, int name) {
  int v = 0; socklen_t n = sizeof(v);
  assert(getsockopt(s, level, name, &v, &n) == 0);
  return v;
}
int main(void) {
  int s = socket(AF_INET, SOCK_STREAM, 0);
  assert(s >= 0 && socket_utils_set_keepalive(s, 30, 10, 6) == 0);
  assert(get(s, SOL_SOCKET, SO_KEEPALIVE) != 0);
  assert(get(s, IPPROTO_TCP, TCP_KEEPIDLE) == 30);
  assert(get(s, IPPROTO_TCP, TCP_KEEPINTVL) == 10);
  assert(get(s, IPPROTO_TCP, TCP_KEEPCNT) == 6);
  close(s);
  assert(socket_utils_set_keepalive(-1, 30, 10, 6) == -1);
  puts("Socket keepalive tests passed");
}
