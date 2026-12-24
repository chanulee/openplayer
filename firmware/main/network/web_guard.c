// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#include "web_guard.h"

#include <ctype.h>
#include <string.h>
#include <strings.h>

// Names only a home network can answer for; an outside site cannot own them.
static const char *const LOCAL_SUFFIXES[] = {
    ".local", ".lan",         ".home",       ".home.arpa",
    ".internal", ".localdomain", ".fritz.box",
};

static bool is_ipv4(const char *s, size_t len) {
  int dots = 0, digits = 0;
  for (size_t i = 0; i < len; i++) {
    if (s[i] == '.' && digits > 0) {
      dots++;
      digits = 0;
    } else if (isdigit((unsigned char)s[i]) && digits < 3) {
      digits++;
    } else {
      return false;
    }
  }
  return dots == 3 && digits > 0;
}

static bool is_local_host(const char *host) {
  if (host[0] == '[') {
    return true; // IPv6 literal
  }
  size_t len = strcspn(host, ":");
  if (len == 0) {
    return false;
  }
  if (is_ipv4(host, len) || !memchr(host, '.', len)) {
    return true; // address, or a bare name such as "openplayer"
  }
  for (size_t i = 0; i < sizeof(LOCAL_SUFFIXES) / sizeof(*LOCAL_SUFFIXES);
       i++) {
    size_t n = strlen(LOCAL_SUFFIXES[i]);
    if (len > n && strncasecmp(host + len - n, LOCAL_SUFFIXES[i], n) == 0) {
      return true;
    }
  }
  return false;
}

bool web_guard_allow(const char *host, const char *origin) {
  if (host && !is_local_host(host)) {
    return false;
  }
  if (!origin) {
    return true; // same-origin GET, or not a browser
  }
  const char *sep = strstr(origin, "://");
  return host && sep && strcasecmp(sep + 3, host) == 0;
}

// Value of a header, NULL when absent, "?" (never allowed) when oversized.
static const char *header(httpd_req_t *req, const char *name, char *buf,
                          size_t size) {
  esp_err_t err = httpd_req_get_hdr_value_str(req, name, buf, size);
  return err == ESP_OK ? buf : err == ESP_ERR_NOT_FOUND ? NULL : "?.?";
}

static bool request_allowed(httpd_req_t *req) {
  char host[96], origin[128];
  return web_guard_allow(header(req, "Host", host, sizeof(host)),
                         header(req, "Origin", origin, sizeof(origin)));
}

static esp_err_t guarded_handler(httpd_req_t *req) {
  if (!request_allowed(req)) {
    httpd_resp_send_err(req, HTTPD_403_FORBIDDEN,
                        "Open this page by the board's IP address");
    return ESP_FAIL;
  }
  return ((esp_err_t (*)(httpd_req_t *))req->user_ctx)(req);
}

static esp_err_t guard_ws(httpd_req_t *req) {
  if (request_allowed(req)) {
    return ESP_OK;
  }
  httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Forbidden");
  return ESP_FAIL;
}

esp_err_t web_guard_register(httpd_handle_t server, const httpd_uri_t *route) {
  httpd_uri_t guarded = *route;
  if (strncmp(route->uri, "/api/", 5) != 0 &&
      strncmp(route->uri, "/ws/", 4) != 0) {
    return httpd_register_uri_handler(server, route);
  }
  if (route->is_websocket) {
    // Later frames carry no headers, so check once at the handshake
    guarded.ws_pre_handshake_cb = guard_ws;
  } else {
    guarded.user_ctx = (void *)route->handler;
    guarded.handler = guarded_handler;
  }
  return httpd_register_uri_handler(server, &guarded);
}
