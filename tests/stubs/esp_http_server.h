// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#pragma once
#include "esp_err.h"
#include <stdbool.h>
typedef void *httpd_handle_t;
typedef struct httpd_req { void *user_ctx; } httpd_req_t;
typedef struct httpd_uri {
  const char *uri;
  int method;
  esp_err_t (*handler)(httpd_req_t *r);
  void *user_ctx;
  bool is_websocket;
  esp_err_t (*ws_pre_handshake_cb)(httpd_req_t *req);
} httpd_uri_t;
#define HTTPD_403_FORBIDDEN 403
#ifdef __cplusplus
extern "C" {
#endif
esp_err_t httpd_register_uri_handler(httpd_handle_t server, const httpd_uri_t *uri);
esp_err_t httpd_req_get_hdr_value_str(httpd_req_t *r, const char *name, char *buf, size_t size);
esp_err_t httpd_resp_send_err(httpd_req_t *r, int code, const char *msg);
#ifdef __cplusplus
}
#endif
